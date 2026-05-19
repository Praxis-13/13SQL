#include "executor/executor.hpp"
#include "storage/pager/pager.hpp"

namespace executar {

	QueryResult::~QueryResult() {
		for (auto& r : rows) {
			for (auto& val : r)
				if (val.type == DATA_TYPE::VARCHAR && val.value.VARCHAR.str) {
					delete[] val.value.VARCHAR.str;
					val.value.VARCHAR.str = nullptr;
				}
		}
	}
	
	Executor::Executor(catalog::Catalog* catalog, const string& data_dir)
	    : catalog_(catalog), data_dir_(data_dir) {}
	
	static uint32_t GetRowSerializedSize(const vector<ColumnValue>& values) {
		uint32_t total = 0;
		for (const auto& val : values) {
			if (val.type == DATA_TYPE::VARCHAR) {
				total += val.value.VARCHAR.size + sizeof(uint16_t);
			} else {
				switch (val.type)
				{
					case DATA_TYPE::INT32:
						total += 4;
						break;
					case DATA_TYPE::FLOAT64:
						total += 8;
						break;
					case DATA_TYPE::BOOL:
						total += 1;
						break;
					default:
						throw runtime_error("Unknown type in size calculation");
				}
			}
		}
		return total;
	}
	
	static void ManualInsertRow(uint8_t* pagePtr, uint8_t* rowPtr, uint32_t size) {
		PageHeader* header         = reinterpret_cast<PageHeader*>(pagePtr);
		uint32_t    spaceNeeded    = size + sizeof(Slot);
		uint32_t    spaceAvailable = header->data_free_start_offset - header->slot_end_offset;
		if (spaceAvailable < spaceNeeded) {
			throw std::runtime_error("Page is full");
		}
		Slot* newSlot          = reinterpret_cast<Slot*>(pagePtr + header->slot_end_offset);
		newSlot->size          = size;
		uint16_t offset        = header->data_free_start_offset - size;
		newSlot->offsetAndFlag = (offset & OFFSET_MASK) | FLAG_MASK;
	
		// Copy row data
		memcpy(pagePtr + offset, rowPtr, size);
	
		// Update header
		header->data_free_start_offset -= size;
		header->slot_end_offset += sizeof(Slot);
	}
	
	QueryResult Executor::Execute(planner::AbstractPlanNode* plan) {
		switch (plan->GetType())
		{
			case planner::PlanNodeType::PROJECT:
				return ExecuteProject(static_cast<planner::ProjectPlanNode*>(plan));
			case planner::PlanNodeType::INSERT:
				return ExecuteInsert(static_cast<planner::InsertPlanNode*>(plan));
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
	
		string                 table_name   = scan_node->GetTableName();
		const catalog::Schema* table_schema = catalog_->GetTableSchema(table_name);
		pager::Pager&          pager        = GetTablePager(table_name);
	
		uint32_t num_pages = pager.page_count();
		uint8_t  buffer[PAGE_SIZE];
	
		for (uint32_t page_id = 0; page_id < num_pages; ++page_id) {
			string err;
			if (!pager.read_page(page_id, buffer, &err)) {
				throw runtime_error("Failed to read page " + to_string(page_id) + ": " + err);
			}
	
			PageHeader* header = reinterpret_cast<PageHeader*>(buffer);
			if (header->magic != 0x13514C) {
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
	
					Schema                   storage_schema = BuildStorageSchema(table_schema);
					std::vector<ColumnValue> deserialized_values =
					    deserializeRow(storage_schema, row_view);
	
					// Evaluate predicates (Selection)
					if (scan_node->HasPredicates()) {
						if (!EvaluatePredicate(deserialized_values, table_schema, scan_node)) {
							// Free deserialized values VARCHAR strings
							for (auto& val : deserialized_values) {
								if (val.type == DATA_TYPE::VARCHAR && val.value.VARCHAR.str) {
									delete[] val.value.VARCHAR.str;
									val.value.VARCHAR.str = nullptr;
								}
							}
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
	
					// Free deserialized values VARCHAR strings
					for (auto& val : deserialized_values) {
						if (val.type == DATA_TYPE::VARCHAR && val.value.VARCHAR.str) {
							delete[] val.value.VARCHAR.str;
							val.value.VARCHAR.str = nullptr;
						}
					}
	
					result.rows.push_back(projected_row);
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
	
			// Free converted values VARCHAR strings
			for (auto& val : row_values) {
				if (val.type == DATA_TYPE::VARCHAR && val.value.VARCHAR.str) {
					delete[] val.value.VARCHAR.str;
					val.value.VARCHAR.str = nullptr;
				}
			}
	
			string   err;
			bool     inserted   = false;
			uint32_t page_count = pager.page_count();
	
			if (page_count > 0) {
				uint32_t last_page_id = page_count - 1;
				uint8_t  page_buffer[PAGE_SIZE];
				if (!pager.read_page(last_page_id, page_buffer, &err)) {
					throw runtime_error("Failed to read last page: " + err);
				}
	
				PageHeader* header          = reinterpret_cast<PageHeader*>(page_buffer);
				uint32_t    space_needed    = size + sizeof(Slot);
				uint32_t    space_available = header->data_free_start_offset - header->slot_end_offset;
	
				if (space_available >= space_needed) {
					ManualInsertRow(page_buffer, row_buffer, size);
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
				memset(page_buffer, 0, PAGE_SIZE);
	
				PageHeader header;
				header.magic                  = 0x13514C;
				header.header_version         = 1;
				header.flags                  = 0;
				header.page_id                = new_page_id;
				header.table_id               = 0;
				header.slot_end_offset        = sizeof(PageHeader);
				header.data_free_start_offset = PAGE_SIZE;
	
				memcpy(page_buffer, &header, sizeof(PageHeader));
				ManualInsertRow(page_buffer, row_buffer, size);
	
				if (!pager.write_page(new_page_id, page_buffer, &err)) {
					throw runtime_error("Failed to write new page: " + err);
				}
			}
		}
	
		return result;
	}
	
	QueryResult Executor::ExecuteCreateTable(planner::CreateTablePlanNode* plan) {
		(void)plan;
		throw runtime_error("CREATE TABLE not implemented in executor");
	}
	
	QueryResult Executor::ExecuteShow(planner::ShowPlanNode* plan) {
		(void)plan;
		throw runtime_error("SHOW not implemented in executor");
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
	
	bool Executor::EvaluatePredicate(const vector<ColumnValue>&      row_values,
	                                 const catalog::Schema*          schema,
	                                 const planner::SeqScanPlanNode* scan_node) {
		const auto& predicates = scan_node->GetPredicates();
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
	
			switch (col_val.type)
			{
				case DATA_TYPE::INT32:
				{
					int lhs = col_val.value.INT32;
					int rhs = 0;
					try {
						rhs = stoi(pred.literal_value);
					} catch (...) {
						throw runtime_error("Type mismatch in WHERE: INT32 column vs '" +
						                    pred.literal_value + "'");
					}
					switch (pred.op)
					{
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
				case DATA_TYPE::BOOL:
				{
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
					switch (pred.op)
					{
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
				case DATA_TYPE::VARCHAR:
				{
					if (!pred.is_string_literal)
						throw runtime_error("Type mismatch: VARCHAR column compared with non-string");
					string lhs(col_val.value.VARCHAR.str, col_val.value.VARCHAR.size);
					int    cmp = lhs.compare(pred.literal_value);
					switch (pred.op)
					{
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
