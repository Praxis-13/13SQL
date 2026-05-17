#include "../../include/executor/filtering.hpp"

#include <stdexcept>
#include <string>

size_t FindColumnIndex(const Schema& schema, const std::string& column_name) {
	for (size_t i = 0; i < schema.columns.size(); i++) {
		if (schema.columns[i].name == column_name) {
			return i;
		}
	}

	throw std::runtime_error("Unknown column in WHERE: " + column_name);
}

static std::string VarCharToString(const VarChar& value) {
	return std::string(value.str, value.size);
}

static bool CompareInt(int left, const std::string& op, int right) {
	if (op == "=")
		return left == right;
	if (op == "!=")
		return left != right;
	if (op == "<")
		return left < right;
	if (op == ">")
		return left > right;
	if (op == "<=")
		return left <= right;
	if (op == ">=")
		return left >= right;

	throw std::runtime_error("Invalid operator in WHERE: " + op);
}

static bool CompareDouble(double left, const std::string& op, double right) {
	if (op == "=")
		return left == right;
	if (op == "!=")
		return left != right;
	if (op == "<")
		return left < right;
	if (op == ">")
		return left > right;
	if (op == "<=")
		return left <= right;
	if (op == ">=")
		return left >= right;

	throw std::runtime_error("Invalid operator in WHERE: " + op);
}

static bool CompareBool(bool left, const std::string& op, bool right) {
	if (op == "=")
		return left == right;
	if (op == "!=")
		return left != right;

	throw std::runtime_error("Only = and != are supported for BOOL.");
}

static bool CompareString(const std::string& left, const std::string& op,
                          const std::string& right) {
	if (op == "=")
		return left == right;
	if (op == "!=")
		return left != right;
	if (op == "<")
		return left < right;
	if (op == ">")
		return left > right;
	if (op == "<=")
		return left <= right;
	if (op == ">=")
		return left >= right;

	throw std::runtime_error("Invalid operator in WHERE: " + op);
}

bool EvaluateFilter(const FilterCondition& condition, const std::vector<ColumnValue>& row,
                    const Schema& schema) {
	size_t index = FindColumnIndex(schema, condition.column_name);

	if (index >= row.size()) {
		throw std::runtime_error("Column index out of row range.");
	}

	const ColumnValue& left = row[index];

	switch (left.type) {
	case DATA_TYPE::INT32: {
		if (!std::holds_alternative<int32_t>(condition.literal)) {
			throw std::runtime_error("Invalid comparison: INT32 column with non-integer literal.");
		}

		return CompareInt(left.value.INT32, condition.op, std::get<int32_t>(condition.literal));
	}

	case DATA_TYPE::FLOAT64: {
		if (!std::holds_alternative<double>(condition.literal)) {
			throw std::runtime_error("Invalid comparison: FLOAT64 column with non-float literal.");
		}

		return CompareDouble(left.value.FLOAT64, condition.op, std::get<double>(condition.literal));
	}

	case DATA_TYPE::BOOL: {
		if (!std::holds_alternative<bool>(condition.literal)) {
			throw std::runtime_error("Invalid comparison: BOOL column with non-boolean literal.");
		}

		return CompareBool(left.value.BOOL, condition.op, std::get<bool>(condition.literal));
	}

	case DATA_TYPE::VARCHAR: {
		if (!std::holds_alternative<std::string>(condition.literal)) {
			throw std::runtime_error("Invalid comparison: VARCHAR column with non-string literal.");
		}

		return CompareString(VarCharToString(left.value.VARCHAR), condition.op,
		                     std::get<std::string>(condition.literal));
	}

	default:
		throw std::runtime_error("Unsupported column type in WHERE.");
	}
}

