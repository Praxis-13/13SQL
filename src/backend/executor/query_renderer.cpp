#include "executor/query_renderer.hpp"
#include <algorithm>
#include <iomanip>
#include <iostream>

std::string QueryRenderer::valueToString(const ColumnValue& col_val) {
    switch (col_val.type)
    {
    case DATA_TYPE::INT32:
		return std::to_string(col_val.value.INT32);
    case DATA_TYPE::FLOAT64:
		return std::to_string(col_val.value.FLOAT64);
    case DATA_TYPE::BOOL:
		return col_val.value.BOOL ? "true" : "false";
    case DATA_TYPE::VARCHAR:
		if (col_val.value.VARCHAR.str == nullptr)
			return "";
		return std::string(col_val.value.VARCHAR.str, col_val.value.VARCHAR.size);
	default:
        return "NULL";
    }
}

void QueryRenderer::render(const executar::QueryResult& result) {
	if (result.column_names.empty()) {
		std::cout << "(empty set)\n";
		return;
	}

	size_t num_columns = result.column_names.size();
	// Print Column
	std::vector<size_t> col_widths(num_columns);
	for (size_t i = 0; i < num_columns; ++i) {
		col_widths[i] = result.column_names[i].length();
	}

	for (const auto& row : result.rows) {
		if (row.size() != num_columns)
			continue;
		for (size_t i = 0; i < num_columns; ++i) {
			std::string str_val = valueToString(row[i]);
			col_widths[i]       = std::max(col_widths[i], str_val.length());
		}
	}

	for (size_t i = 0; i < num_columns; ++i) {
		std::cout << std::left << std::setw(col_widths[i]) << result.column_names[i];
		if (i < num_columns - 1) {
			std::cout << " | ";
		}
	}
	std::cout << "\n";

	for (size_t i = 0; i < num_columns; ++i) {
		std::cout << std::string(col_widths[i], '-');
		if (i < num_columns - 1) {
			std::cout << "-+-"; 
		}
	}
	std::cout << "\n";

	if (result.rows.empty()) {
		std::cout << "(0 rows in set)\n";
		return;
	}

	for (const auto& row : result.rows) {
		if (row.size() != num_columns) {
			std::cerr << "[Runtime Error] Mismatched column count.\n";
			continue;
		}

		for (size_t i = 0; i < num_columns; ++i) {
			std::cout << std::left << std::setw(col_widths[i]) << valueToString(row[i]);
			if (i < num_columns - 1) {
				std::cout << " | ";
			}
		}
		std::cout << "\n";
	}
}
