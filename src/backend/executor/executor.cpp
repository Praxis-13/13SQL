#include "executor/executor.hpp"
#include "page_ops.hpp"
#include "storage/pager/pager.hpp"

#include <cstdio>

namespace executar {
Executor::Executor(catalog::Catalog* catalog, const string& data_dir)
    : catalog_(catalog), data_dir_(data_dir) {}

QueryResult Executor::Execute(planner::AbstractPlanNode* plan) {
	switch (plan->GetType()) {
	case planner::PlanNodeType::PROJECT:
		return ExecuteProject(static_cast<planner::ProjectPlanNode*>(plan));
	case planner::PlanNodeType::INSERT:
		return ExecuteInsert(static_cast<planner::InsertPlanNode*>(plan));
	case planner::PlanNodeType::CREATE_TABLE:
		return ExecuteCreateTable(static_cast<planner::CreateTablePlanNode*>(plan));
	case planner::PlanNodeType::SHOW:
		return ExecuteShow(static_cast<planner::ShowPlanNode*>(plan));
	case planner::PlanNodeType::DELETE:
		return ExecuteDelete(static_cast<planner::DeletePlanNode*>(plan));
	default:
		throw runtime_error("Unknown/unsupported plan node type: " +
		                    to_string(static_cast<int>(plan->GetType())));
	}
}

QueryResult Executor::ExecuteProject(planner::ProjectPlanNode* plan) {
	planner::AbstractPlanNode* child = const_cast<planner::AbstractPlanNode*>(plan->GetChildAt(0));
	if (!child) {
		throw runtime_error("Project node has no child");
	}
	if (child->GetType() == planner::PlanNodeType::SEQ_SCAN) {
		auto scan_node = static_cast<planner::SeqScanPlanNode*>(child);
		return ExecuteSeqScan(scan_node, plan->GetProjectColumns());
	}
	throw runtime_error("Unsupported child node type for Project: " +
	                    to_string(static_cast<int>(child->GetType())));
}

QueryResult Executor::ExecuteSeqScan(planner::SeqScanPlanNode*         scan_node,
                                     const vector<catalog::ColumnDef>& project_columns) {
	QueryResult result;
	for (const auto& col : project_columns) {
		result.column_names.push_back(col.name);
	}

	string                 table_name     = scan_node->GetTableName();
	const catalog::Schema* table_schema   = catalog_->GetTableSchema(table_name);
	Schema                 storage_schema = BuildStorageSchema(table_schema);
	pager::Pager&          pager          = GetTablePager(table_name);

	uint32_t num_pages = pager.page_count();
	uint8_t  buffer[PAGE_SIZE];

	for (uint32_t page_id = 0; page_id < num_pages; ++page_id) {
		string err;
		if (!pager.read_page(page_id, buffer, &err)) {
			throw runtime_error("Failed to read page " + to_string(page_id) + ": " + err);
		}

		PageHeader* header = reinterpret_cast<PageHeader*>(buffer);
		if (header->magic != PAGE_MAGIC) {
			continue;
		}

		uint32_t num_slots = (header->slot_end_offset - sizeof(PageHeader)) / sizeof(Slot);
		Slot*    slots     = reinterpret_cast<Slot*>(buffer + sizeof(PageHeader));

		for (uint32_t i = 0; i < num_slots; ++i) {
			Slot& slot = slots[i];
			if (slot.offsetAndFlag & FLAG_MASK) {
				uint32_t offset = slot.offsetAndFlag & OFFSET_MASK;
				Row      row_view;
				row_view.row_ptr  = buffer + offset;
				row_view.row_size = slot.size;

				std::vector<ColumnValue> deserialized_values =
				    deserializeRow(storage_schema, row_view);

				// Evaluate predicates (Selection)
				if (scan_node->HasPredicates()) {
					if (!EvaluatePredicate(deserialized_values, table_schema, scan_node->GetPredicates())) {
						FreeValues(deserialized_values);
						continue;
					}
				}

				// Apply Projection
				vector<ColumnValue> projected_row;
				for (const auto& proj_col : project_columns) {
					size_t      col_idx    = static_cast<size_t>(-1);
					const auto& table_cols = table_schema->GetColumns();
					for (size_t c = 0; c < table_cols.size(); ++c) {
						if (table_cols[c].name == proj_col.name) {
							col_idx = c;
							break;
						}
					}

					if (col_idx == static_cast<size_t>(-1)) {
						throw runtime_error("Projected column " + proj_col.name +
						                    " not found in schema");
					}

					const ColumnValue& original_val = deserialized_values[col_idx];
					if (original_val.type == DATA_TYPE::VARCHAR) {
						uint16_t len = original_val.value.VARCHAR.size;
						char*    buf = new char[len + 1];
						memcpy(buf, original_val.value.VARCHAR.str, len);
						buf[len] = '\0';
						projected_row.push_back(ColumnValue(VarChar{buf, len}));
					} else {
						projected_row.push_back(original_val);
					}
				}

				FreeValues(deserialized_values);
				result.rows.push_back(std::move(projected_row));
			}
		}
	}

	return result;
}

QueryResult Executor::ExecuteInsert(planner::InsertPlanNode* plan) {
	QueryResult            result;
	string                 table_name   = plan->GetTableName();
	const catalog::Schema* table_schema = catalog_->GetTableSchema(table_name);
	pager::Pager&          pager        = GetTablePager(table_name);

	const auto& columns        = table_schema->GetColumns();
	Schema      storage_schema = BuildStorageSchema(table_schema);

	int row_count = 0;

	for (const auto& row_strings : plan->GetRawValues()) {
		if (row_strings.size() != columns.size()) {
			throw runtime_error("Insert column count mismatch: expected " +
			                    to_string(columns.size()) + ", got " +
			                    to_string(row_strings.size()));
		}

		vector<ColumnValue> row_values;
		for (size_t i = 0; i < row_strings.size(); ++i) {
			row_values.push_back(StringToColumnValue(row_strings[i], columns[i].type));
		}

		uint32_t size = GetRowSerializedSize(row_values);
		uint8_t  row_buffer[PAGE_SIZE];
		Row      free_row;
		free_row.row_ptr  = row_buffer;
		free_row.row_size = size;

		serializeRow(storage_schema, row_values, free_row);
		FreeValues(row_values);

		string   err;
		bool     inserted   = false;
		uint32_t page_count = pager.page_count();

		if (page_count > 0) {
			uint32_t last_page_id = page_count - 1;
			uint8_t  page_buffer[PAGE_SIZE];
			if (!pager.read_page(last_page_id, page_buffer, &err)) {
				throw runtime_error("Failed to read last page: " + err);
			}

			uint32_t space_needed    = size + sizeof(Slot);
			uint32_t space_available = GetPageFreeSpace(page_buffer);

			if (space_available >= space_needed) {
				InsertRowIntoPage(page_buffer, row_buffer, size);
				if (!pager.write_page(last_page_id, page_buffer, &err)) {
					throw runtime_error("Failed to write page: " + err);
				}
				inserted = true;
			}
		}

		if (!inserted) {
			uint32_t new_page_id;
			if (!pager.allocate_page(new_page_id, &err)) {
				throw runtime_error("Failed to allocate new page: " + err);
			}

			uint8_t page_buffer[PAGE_SIZE];
			InitPageHeader(page_buffer, new_page_id);
			InsertRowIntoPage(page_buffer, row_buffer, size);

			if (!pager.write_page(new_page_id, page_buffer, &err)) {
				throw runtime_error("Failed to write new page: " + err);
			}
		}

		++row_count;
	}

	result.column_names = {"rows_inserted"};
	std::vector<ColumnValue> row;
	row.emplace_back(row_count);
	result.rows.push_back(std::move(row));
	return result;
}

QueryResult Executor::ExecuteCreateTable(planner::CreateTablePlanNode* plan) {
	catalog_->CreateTable(plan->GetTableName(), plan->GetColumns());

	QueryResult result;
	result.column_names = {"success"};
	char* msg = new char[64];
	int len = std::snprintf(msg, 64, "table '%s' created", plan->GetTableName().c_str());
	std::vector<ColumnValue> row;
	row.emplace_back(VarChar{msg, static_cast<uint16_t>(len)});
	result.rows.push_back(std::move(row));
	return result;
}

QueryResult Executor::ExecuteShow(planner::ShowPlanNode* plan) {
	QueryResult result;

	if (plan->IsShowTables()) {
		result.column_names = {"Table Name"};
		auto tables = catalog_->GetTableNames();
		for (const auto& t : tables) {
			char* name = new char[t.size() + 1];
			std::memcpy(name, t.c_str(), t.size() + 1);
			std::vector<ColumnValue> row;
			row.emplace_back(VarChar{name, static_cast<uint16_t>(t.size())});
			result.rows.push_back(std::move(row));
		}
	} else {
		result.column_names = {"Column Name", "Type", "Size"};
		auto schema = catalog_->GetTableSchema(plan->GetTableName());
		for (const auto& col : schema->GetColumns()) {
			std::string type_str = catalog::DataTypeToString(col.type);
			std::string size_str = std::to_string(col.size);

			char* cname = new char[col.name.size() + 1];
			std::memcpy(cname, col.name.c_str(), col.name.size() + 1);
			char* tname = new char[type_str.size() + 1];
			std::memcpy(tname, type_str.c_str(), type_str.size() + 1);
			char* sname = new char[size_str.size() + 1];
			std::memcpy(sname, size_str.c_str(), size_str.size() + 1);

			std::vector<ColumnValue> row;
			row.emplace_back(VarChar{cname, static_cast<uint16_t>(col.name.size())});
			row.emplace_back(VarChar{tname, static_cast<uint16_t>(type_str.size())});
			row.emplace_back(VarChar{sname, static_cast<uint16_t>(size_str.size())});
			result.rows.push_back(std::move(row));
		}
	}

	return result;
}

QueryResult Executor::ExecuteDelete(planner::DeletePlanNode* plan) {
	string                 table_name   = plan->GetTableName();
	const catalog::Schema* table_schema = catalog_->GetTableSchema(table_name);
	Schema                 storage_schema = BuildStorageSchema(table_schema);
	pager::Pager&          pager          = GetTablePager(table_name);

	uint32_t num_pages = pager.page_count();
	uint8_t  buffer[PAGE_SIZE];
	int      deleted_count = 0;

	for (uint32_t page_id = 0; page_id < num_pages; ++page_id) {
		string err;
		if (!pager.read_page(page_id, buffer, &err)) {
			throw runtime_error("Failed to read page " + to_string(page_id) + ": " + err);
		}

		PageHeader* header = reinterpret_cast<PageHeader*>(buffer);
		if (header->magic != PAGE_MAGIC) {
			continue;
		}

		uint32_t num_slots = (header->slot_end_offset - sizeof(PageHeader)) / sizeof(Slot);
		Slot*    slots     = reinterpret_cast<Slot*>(buffer + sizeof(PageHeader));
		bool     page_dirty = false;

		for (uint32_t i = 0; i < num_slots; ++i) {
			Slot& slot = slots[i];
			if (!(slot.offsetAndFlag & FLAG_MASK)) {
				continue;
			}

			uint32_t offset = slot.offsetAndFlag & OFFSET_MASK;
			Row      row_view;
			row_view.row_ptr  = buffer + offset;
			row_view.row_size = slot.size;

			vector<ColumnValue> row_values =
			    deserializeRow(storage_schema, row_view);

			bool should_delete = true;
			if (plan->HasPredicates()) {
				should_delete = EvaluatePredicate(row_values, table_schema, plan->GetPredicates());
			}

			FreeValues(row_values);

			if (should_delete) {
				slot.offsetAndFlag &= ~FLAG_MASK;
				page_dirty = true;
				++deleted_count;
			}
		}

		if (page_dirty) {
			if (!pager.write_page(page_id, buffer, &err)) {
				throw runtime_error("Failed to write page after delete: " + err);
			}
		}
	}

	QueryResult result;
	result.column_names = {"rows_deleted"};
	vector<ColumnValue> row;
	row.emplace_back(deleted_count);
	result.rows.push_back(move(row));
	return result;
}

Schema Executor::BuildStorageSchema(const catalog::Schema* cat_schema) {
	Schema storage_schema;
	storage_schema.id   = 0;
	storage_schema.name = "table";

	for (const auto& col : cat_schema->GetColumns()) {
		DATA_TYPE stype;
		uint16_t  max_size = 0;
		switch (col.type) {
		case catalog::DataType::INT32:
			stype = DATA_TYPE::INT32;
			break;
		case catalog::DataType::VARCHAR:
			stype    = DATA_TYPE::VARCHAR;
			max_size = static_cast<uint16_t>(col.size);
			break;
		case catalog::DataType::BOOLEAN:
			stype = DATA_TYPE::BOOL;
			break;
		}
		storage_schema.columns.emplace_back(col.name, stype, max_size);
	}

	return storage_schema;
}

ColumnValue Executor::StringToColumnValue(const string& str, catalog::DataType type) {
	switch (type) {
	case catalog::DataType::INT32: {
		size_t pos = 0;
		int    val = stoi(str, &pos);
		if (pos != str.size()) {
			throw runtime_error("Invalid integer value: '" + str + "'");
		}
		return ColumnValue(val);
	}
	case catalog::DataType::VARCHAR: {
		uint16_t len = static_cast<uint16_t>(str.size());
		char*    buf = new char[len + 1];
		memcpy(buf, str.c_str(), len);
		buf[len] = '\0';
		return ColumnValue(VarChar{buf, len});
	}
	case catalog::DataType::BOOLEAN: {
		string lower;
		lower.reserve(str.size());
		for (unsigned char c : str) {
			lower.push_back(static_cast<char>(tolower(c)));
		}
		if (lower == "true" || lower == "1")
			return ColumnValue(true);
		if (lower == "false" || lower == "0")
			return ColumnValue(false);
		throw runtime_error("Invalid boolean value: '" + str + "'");
	}
	default:
		throw runtime_error("Unknown data type for conversion");
	}
}

bool Executor::EvaluatePredicate(const vector<ColumnValue>&        row_values,
                                 const catalog::Schema*            schema,
                                 const vector<planner::PredicateInfo>& predicates) {
	const auto& col_defs   = schema->GetColumns();

	for (const auto& pred : predicates) {
		size_t col_idx = static_cast<size_t>(-1);
		for (size_t i = 0; i < col_defs.size(); ++i)
			if (col_defs[i].name == pred.column_name) {
				col_idx = i;
				break;
			}
		if (col_idx == static_cast<size_t>(-1)) {
			throw runtime_error("Unknown column in WHERE: " + pred.column_name);
		}

		const ColumnValue& col_val = row_values[col_idx];
		bool               matched = false;

		switch (col_val.type) {
		case DATA_TYPE::INT32: {
			int lhs = col_val.value.INT32;
			int rhs = 0;
			try {
				rhs = stoi(pred.literal_value);
			} catch (...) {
				throw runtime_error("Type mismatch in WHERE: INT32 column vs '" +
				                    pred.literal_value + "'");
			}
			switch (pred.op) {
			case OP_EQ:
				matched = (lhs == rhs);
				break;
			case OP_NE:
				matched = (lhs != rhs);
				break;
			case OP_LT:
				matched = (lhs < rhs);
				break;
			case OP_LE:
				matched = (lhs <= rhs);
				break;
			case OP_GT:
				matched = (lhs > rhs);
				break;
			case OP_GE:
				matched = (lhs >= rhs);
				break;
			default:
				throw runtime_error("Unsupported operator for INT32");
			}
			break;
		}
		case DATA_TYPE::BOOL: {
			bool   lhs = col_val.value.BOOL;
			bool   rhs = false;
			string lower;
			lower.reserve(pred.literal_value.size());
			for (unsigned char c : pred.literal_value)
				lower.push_back(static_cast<char>(tolower(c)));
			if (lower == "true" || lower == "1")
				rhs = true;
			else if (lower == "false" || lower == "0")
				rhs = false;
			else
				throw runtime_error("Invalid boolean literal in WHERE");
			switch (pred.op) {
			case OP_EQ:
				matched = (lhs == rhs);
				break;
			case OP_NE:
				matched = (lhs != rhs);
				break;
			default:
				throw runtime_error("Unsupported operator for BOOL");
			}
			break;
		}
		case DATA_TYPE::VARCHAR: {
			if (!pred.is_string_literal)
				throw runtime_error("Type mismatch: VARCHAR column compared with non-string");
			string lhs(col_val.value.VARCHAR.str, col_val.value.VARCHAR.size);
			int    cmp = lhs.compare(pred.literal_value);
			switch (pred.op) {
			case OP_EQ:
				matched = (cmp == 0);
				break;
			case OP_NE:
				matched = (cmp != 0);
				break;
			case OP_LT:
				matched = (cmp < 0);
				break;
			case OP_LE:
				matched = (cmp <= 0);
				break;
			case OP_GT:
				matched = (cmp > 0);
				break;
			case OP_GE:
				matched = (cmp >= 0);
				break;
			default:
				throw runtime_error("Unsupported operator for VARCHAR");
			}
			break;
		}
		default:
			throw runtime_error("Unsupported data type in WHERE");
		}

		if (!matched) {
			return false;
		}
	}

	return true;
}

pager::Pager& Executor::GetTablePager(const string& table_name) {
	auto it = pagers_.find(table_name);
	if (it != pagers_.end())
		return *it->second;

	auto pager = make_unique<pager::Pager>(TableDataPath(table_name));
	if (!pager->is_open())
		throw runtime_error("Failed to open data file for table: " + table_name);
	pager::Pager* ptr   = pager.get();
	pagers_[table_name] = move(pager);
	return *ptr;
}

string Executor::TableDataPath(const string& table_name) const {
	return data_dir_ + "/" + table_name + ".db";
}
} // namespace executar
