#include "executor/executor.hpp"
#include "storage/pager/pager.hpp"


namespace executar
{
	QueryResult::~QueryResult()
	{
		for (auto& r : rows) {
			for (auto& val : r)
				if (val.type == DATA_TYPE::VARCHAR && val.value.VARCHAR.str)
				{
					delete[] val.value.VARCHAR.str;
					val.value.VARCHAR.str = nullptr;
				}
		}
	}

	Executor::Executor(catalog::Catalog* catalog, const string& data_dir)
		: catalog_(catalog), data_dir_(data_dir) {}

	QueryResult Executor::Execute(planner::AbstractPlanNode* plan) {
		switch (plan->GetType())
		{
			//case planner::PlanNodeType::PROJECT:
			//	return ExecuteProject(static_cast<planner::ProjectPlanNode*>(plan));
			//case planner::PlanNodeType::INSERT:
				//return ExecuteInsert(static_cast<planner::InsertPlanNode*>(plan));
			//case planner::PlanNodeType::CREATE_TABLE:
			//	return ExecuteCreateTable(static_cast<planner::CreateTablePlanNode*>(plan));
			//case planner::PlanNodeType::SHOW:
				//return ExecuteShow(static_cast<planner::ShowPlanNode*>(plan));
			default:
				throw runtime_error("Unknown plan node type: " +
										to_string(static_cast<int>(plan->GetType())));
		}
	}

	Schema Executor::BuildStorageSchema(const catalog::Schema* cat_schema)
	{
		Schema storage_schema;
		storage_schema.id   = 0;
		storage_schema.name = "table";

		for (const auto& col : cat_schema->GetColumns()) {
			DATA_TYPE stype;
			uint16_t  max_size = 0;
			switch (col.type)
			{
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

	ColumnValue Executor::StringToColumnValue(const string& str, catalog::DataType type)
	{
		switch (type)
		{
			case catalog::DataType::INT32: 
			{
					size_t pos = 0;
					int val = stoi(str, &pos);
					if (pos != str.size()) {
						throw runtime_error("Invalid integer value: '" + str + "'");
					}
					return ColumnValue(val);
			}
			case catalog::DataType::VARCHAR:
			{
					uint16_t len = static_cast<uint16_t>(str.size());
					char*    buf = new char[len + 1];
					memcpy(buf, str.c_str(), len);
					buf[len] = '\0';
					return ColumnValue(VarChar{buf, len});
			}
			case catalog::DataType::BOOLEAN:
			{
					string lower;
					lower.reserve(str.size());
					for (unsigned char c : str) {
						lower.push_back(static_cast<char>(tolower(c)));
					}
					if (lower == "true" || lower == "1") return ColumnValue(true);
					if (lower == "false" || lower == "0") return ColumnValue(false);
					throw runtime_error("Invalid boolean value: '" + str + "'");
			}
			default:
					throw runtime_error("Unknown data type for conversion");
		}
	}

	bool Executor::EvaluatePredicate(const vector<ColumnValue>& row_values,
									const catalog::Schema*           schema,
									const planner::SeqScanPlanNode*  scan_node)
	{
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

			switch (col_val.type)
			{
				case DATA_TYPE::INT32:
				{
					int lhs = col_val.value.INT32;
					int rhs = 0;
					try { rhs = stoi(pred.literal_value); }
					catch (...) {
						throw runtime_error("Type mismatch in WHERE: INT32 column vs '" +
												pred.literal_value + "'");
					}
					switch (pred.op)
					{
						case OP_EQ:
							return lhs == rhs;
						case OP_NE:
							return lhs != rhs;
						case OP_LT:
							return lhs < rhs;
						case OP_LE:
							return lhs <= rhs;
						case OP_GT:
							return lhs > rhs;
						case OP_GE:
							return lhs >= rhs;
						default:
							throw runtime_error("Unsupported operator for INT32");
					}
				}
				case DATA_TYPE::BOOL:
				{
					bool lhs = col_val.value.BOOL;
					bool rhs = false;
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
							return lhs == rhs;
						case OP_NE:
							return lhs != rhs;
						default:
							throw runtime_error("Unsupported operator for BOOL");
					}
				}
				case DATA_TYPE::VARCHAR:
				{
					if (!pred.is_string_literal)
						throw runtime_error("Type mismatch: VARCHAR column compared with non-string");
					string lhs(col_val.value.VARCHAR.str, col_val.value.VARCHAR.size);
					int cmp = lhs.compare(pred.literal_value);
					switch (pred.op)
					{
						case OP_EQ:
							return cmp == 0;
						case OP_NE:
							return cmp != 0;
						case OP_LT:
							return cmp < 0;
						case OP_LE:
							return cmp <= 0;
						case OP_GT:
							return cmp > 0;
						case OP_GE:
							return cmp >= 0;
						default:
							throw runtime_error("Unsupported operator for VARCHAR");
					}
				}
				default:
					throw runtime_error("Unsupported data type in WHERE");
				}
		}

		return true;
	}

	pager::Pager& Executor::GetTablePager(const string& table_name)
	{
		auto it = pagers_.find(table_name);
		if (it != pagers_.end())
			return *it->second;

		auto pager = make_unique<pager::Pager>(TableDataPath(table_name));
		if (!pager->is_open())
			throw runtime_error("Failed to open data file for table: " + table_name);
		pager::Pager* ptr = pager.get();
		pagers_[table_name] = move(pager);
		return *ptr;
	}

	string Executor::TableDataPath(const string& table_name) const
	{
		return data_dir_ + "/" + table_name + ".db";
	}
}
