#ifndef ROW_STORAGE_H
#define ROW_STORAGE_H
#include "row_storage_format.hpp"
/*
 types
 INT32
 FLOAT64
 BOOL
 VARCHAR
 */

#include <cstdint>
#include <vector>

enum class DATA_TYPE : uint8_t {
	VARCHAR,
	FLOAT64,
	INT32,
	BOOL,
};

struct TypeInfo {
	uint16_t fixed_size;
	bool     is_variable;
};

static constexpr TypeInfo TYPE_INFO[]{{0, true},   // VARCHAR,
                                      {8, false},  // FLOAT64
                                      {4, false},  // INT32
                                      {1, false}}; // BOOL

struct Column {
  public:
	DATA_TYPE type;
	uint16_t  max_size; // how mush we can store in this column, now how mush we store in it.
	Column(DATA_TYPE type, uint16_t size = 0) : type(type), max_size(size) {};
};

class Schema {
  public:
	std::vector<Column> columns;
};

struct VarChar {

	char*    str;
	uint16_t size;
};

struct ColumnValue {
	DATA_TYPE type;
	union {
		int     INT32;
		double  FLOAT64;
		bool    BOOL;
		VarChar VARCHAR;
	} value;

	ColumnValue(int value);
	ColumnValue(double value);
	ColumnValue(bool value);
	ColumnValue(VarChar& value);
};

// take  free row from page and dump the values into it;
void serializeRow(Schema& schema, std::vector<ColumnValue>& values, Row& free_row);

// take a row and return it as avector of values

std::vector<ColumnValue> deserializeRow(Schema& shema, Row& valid_row);
#endif
