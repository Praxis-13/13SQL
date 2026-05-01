#include "row_storage.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <vector>

ColumnValue::ColumnValue(int value) {
	this->type        = DATA_TYPE::INT32;
	this->value.INT32 = value;
};
ColumnValue::ColumnValue(double value) {
	this->type          = DATA_TYPE::FLOAT64;
	this->value.FLOAT64 = value;
};
ColumnValue::ColumnValue(bool value) {
	this->type       = DATA_TYPE::BOOL;
	this->value.BOOL = value;
};
ColumnValue::ColumnValue(VarChar& value) {
	this->type          = DATA_TYPE::VARCHAR;
	this->value.VARCHAR = value;
};

uint32_t calcValuesSize(const std::vector<ColumnValue>& values) {

	uint32_t totalSize = 0;
	uint32_t valuesLen = values.size();
	for (uint32_t i = 0; i < valuesLen; i++) {
		if (values[i].type == DATA_TYPE::VARCHAR) {
			totalSize += values[i].value.VARCHAR.size + sizeof(uint16_t);
		} else {
			totalSize += TYPE_INFO[static_cast<uint8_t>(values[i].type)].fixed_size;
		}
	}
	return totalSize;
}
void serializeRow(Schema& schema, std::vector<ColumnValue>& values, Row& free_row) {

	if (schema.columns.size() != values.size()) {
		throw std::runtime_error("unmatched schema with values");
	}
	uint16_t size  = 0;
	uint8_t* start = free_row.row_ptr;
	uint8_t* end   = free_row.row_ptr + free_row.row_size;
	for (unsigned int i = 0; i < values.size(); i++) {
		if (values[i].type != schema.columns[i].type) {
			throw std::runtime_error("type mismmatch");
		}
		size = TYPE_INFO[static_cast<uint8_t>(values[i].type)].fixed_size;
		switch (values[i].type) {
		case DATA_TYPE::FLOAT64:
			if (start + size > end) {
				throw std::runtime_error("row is full");
			}
			memcpy(start, &values[i].value.FLOAT64, size);
			break;
		case DATA_TYPE::VARCHAR:
			if (start + sizeof(values[i].value.VARCHAR.size) + values[i].value.VARCHAR.size > end) {
				throw std::runtime_error("row is full");
			}
			memcpy(start, &values[i].value.VARCHAR.size, sizeof(values[i].value.VARCHAR.size));
			start += sizeof(values[i].value.VARCHAR.size);
			memcpy(start, values[i].value.VARCHAR.str, values[i].value.VARCHAR.size);
			start += values[i].value.VARCHAR.size;
			break;
		case DATA_TYPE::INT32:
			if (start + size > end) {
				throw std::runtime_error("row is full");
			}
			memcpy(start, &values[i].value.INT32, size);
			break;
		case DATA_TYPE::BOOL:
			if (start + size > end) {
				throw std::runtime_error("row is full");
			}
			memcpy(start, &values[i].value.BOOL, size);
			break;
		}
		start += size;
	}
}
std::vector<ColumnValue> deserializeRow(Schema& shema, Row& valid_row) {
	std::vector<ColumnValue> values;
	uint8_t*                 start      = valid_row.row_ptr;
	uint8_t*                 end        = start + valid_row.row_size;
	uint16_t                 size       = 0;
	int                      i          = 0;
	double                   d          = 0;
	bool                     b          = true;
	uint16_t                 varSize    = 0;
	size_t                   uint16Size = sizeof(uint16_t);
	VarChar                  v;
	for (auto& column : shema.columns) {
		size = TYPE_INFO[static_cast<uint8_t>(column.type)].fixed_size;
		if (start + size > end) {
			throw std::runtime_error("read end of row");
		}
		switch (column.type) {

			//   INT32
		case DATA_TYPE::INT32:
			memcpy(&i, start, size);
			values.emplace_back(i);
			break;

			//   FLOAT64
		case DATA_TYPE::FLOAT64:
			memcpy(&d, start, size);
			values.emplace_back(d);
			break;

			//   BOOL
		case DATA_TYPE::BOOL:
			memcpy(&b, start, size);
			values.emplace_back(b);
			break;

			// VARCHAR
		case DATA_TYPE::VARCHAR:
			memcpy(&varSize, start, uint16Size);
			v.size = varSize;

			if (start + uint16Size + v.size > end) {
				throw std::runtime_error("read end of row");
			}
			start += uint16Size;
			v.str = new char[v.size + 1];
			memcpy(v.str, start, v.size);
			values.emplace_back(v);
			start += v.size;
		}
		start += size;
	}

	return values;
}
