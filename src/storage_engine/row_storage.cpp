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
ColumnValue::ColumnValue(const VarChar& value) {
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
		if (start + size > end) {
			throw std::runtime_error("overflow");
		}
		switch (values[i].type) {
		case DATA_TYPE::FLOAT64:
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
			memcpy(start, &values[i].value.INT32, size);
			break;
		case DATA_TYPE::BOOL:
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
	uint16_t                 varSize    = 0;
	size_t                   uint16Size = sizeof(uint16_t);
	for (auto& column : shema.columns) {
		size = TYPE_INFO[static_cast<uint8_t>(column.type)].fixed_size;
		if (start + size > end) {
			throw std::runtime_error("overflow");
		}
		switch (column.type) {

			//   INT32
		case DATA_TYPE::INT32: {
			int i = 0;
			memcpy(&i, start, size);
			values.emplace_back(i);
			break;
		}
			//   FLOAT64
		case DATA_TYPE::FLOAT64: {
			double d = 0;
			memcpy(&d, start, size);
			values.emplace_back(d);
			break;
		}
			//   BOOL
		case DATA_TYPE::BOOL: {
			bool b = true;
			memcpy(&b, start, size);
			values.emplace_back(b);
			break;
		}
			// VARCHAR
		case DATA_TYPE::VARCHAR: {
			if (start + uint16Size > end) {
				throw std::runtime_error("overflow");
			}
			VarChar v;
			memcpy(&varSize, start, uint16Size);
			v.size = varSize;
			start += uint16Size;

			if (start + v.size > end) {
				throw std::runtime_error("overflow");
			}
			v.str         = new char[v.size + 1];
			v.str[v.size] = '\0';
			memcpy(v.str, start, v.size);
			values.emplace_back(v);
			start += v.size;
			continue;
		}
		}
		start += size;
	}

	return values;
}

/*
  [shcema name len  : 2 byte  ]
  [schema name      : bytes   ]
  [column count     : 2 byte  ]
  REPEATED column count TIMES:
    [column name len  : 2 byte  ]
    [column name      : bytes   ]
    [column type      : 1 byte  ]
    [column max size  : 2 byte  ]
Note:
- All integers are stored in native endianness (not portable yet)
- Strings are stored as raw bytes (no null terminator)
- column_max_size is meaningful only for VARCHAR
- Layout is packed (no padding or alignment)

*/

void serializeSchema(Schema& schema, Row& row) {
	uint16_t name_len = schema.name.size();
	uint8_t* start    = row.row_ptr;
	uint8_t* end      = row.row_ptr + row.row_size;
	if (start + sizeof(uint64_t) > end) {
		throw std::runtime_error("overflow");
	}
	memcpy(start, &schema.id, sizeof(uint64_t));
	start += sizeof(uint64_t);
	if (start + sizeof(uint16_t) > end) {
		throw std::runtime_error("overflow");
	}
	memcpy(start, &name_len, sizeof(uint16_t));
	start += sizeof(uint16_t);
	if (start + name_len > end) {
		throw std::runtime_error("overflow");
	}
	memcpy(start, schema.name.data(), name_len);
	start += name_len;

	uint16_t column_count = schema.columns.size();
	if (sizeof(uint16_t) + start > end) {
		throw std::runtime_error("overflow");
	}
	memcpy(start, &column_count, sizeof(uint16_t));
	start += sizeof(uint16_t);
	for (auto& col : schema.columns) {
		name_len = col.name.size();
		if (start + sizeof(uint16_t) > end) {
			throw std::runtime_error("overflow");
		}
		memcpy(start, &name_len, sizeof(uint16_t));
		start += sizeof(uint16_t);
		if (start + name_len > end) {
			throw std::runtime_error("overflow");
		}
		memcpy(start, col.name.data(), name_len);
		start += name_len;
		if (start + 1 > end) {
			throw std::runtime_error("overflow");
		}
		memcpy(start, &col.type, 1);
		start++;
		if (start + sizeof(uint16_t) > end) {
			throw std::runtime_error("overflow");
		}
		memcpy(start, &col.max_size, sizeof(uint16_t));
		start += sizeof(uint16_t);
	}
}
Schema deserializeSchema(Row& row) {
	Schema      schema;
	uint8_t*    start        = row.row_ptr;
	uint8_t*    end          = row.row_ptr + row.row_size;
	uint16_t    name_len     = 0;
	uint16_t    column_count = 0;
	DATA_TYPE   column_type;
	uint16_t    max_size = 0;
	std::string name;
	if (start + sizeof(uint64_t) > end) {
		throw std::runtime_error("overflow");
	}
	memcpy(&schema.id, start, sizeof(uint64_t));
	start += sizeof(uint64_t);
	if (start + sizeof(uint16_t) > end) {
		throw std::runtime_error("overflow");
	}
	memcpy(&name_len, start, sizeof(uint16_t));
	start += sizeof(uint16_t);
	if (start + name_len > end) {
		throw std::runtime_error("overflow");
	}
	schema.name = std::string((char*)start, name_len);
	start += name_len;
	if (start + sizeof(uint16_t) > end) {
		throw std::runtime_error("overflow");
	}
	memcpy(&column_count, start, sizeof(uint16_t));
	start += sizeof(uint16_t);
	for (uint16_t i = 0; i < column_count; i++) {
		if (start + sizeof(uint16_t) > end) {
			throw std::runtime_error("overflow");
		}
		memcpy(&name_len, start, sizeof(uint16_t));
		start += sizeof(uint16_t);
		if (start + name_len > end) {
			throw std::runtime_error("overflow");
		}
		name = std::string((char*)start, name_len);
		start += name_len;
		if (start + sizeof(uint8_t) > end) {
			throw std::runtime_error("overflow");
		}
		memcpy(&column_type, start, sizeof(uint8_t));
		start += sizeof(uint8_t);
		if (start + sizeof(uint16_t) > end) {
			throw std::runtime_error("overflow");
		}
		memcpy(&max_size, start, sizeof(uint16_t));
		start += sizeof(uint16_t);
		schema.columns.emplace_back(name, column_type, max_size);
	}
	return schema;
}
