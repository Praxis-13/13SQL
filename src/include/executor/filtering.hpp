#ifndef FILTERING_HPP
#define FILTERING_HPP

#include "../../storage_engine/row_storage.hpp"

#include <string>
#include <variant>
#include <vector>

using FilterValue = std::variant<int32_t, double, bool, std::string>;

struct FilterCondition {
	std::string column_name; // example: "age"
	std::string op;          // example: ">"
	FilterValue literal;     // example: 10
};

size_t FindColumnIndex(const Schema& schema, const std::string& column_name);

bool EvaluateFilter(const FilterCondition& condition, const std::vector<ColumnValue>& row,
                    const Schema& schema);

#endif
