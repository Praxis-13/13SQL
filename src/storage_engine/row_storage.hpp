#ifndef ROW_STORAGE_H
#define ROW_STORAGE_H

#include "row_storage_format.hpp"

#include <cstdint>
#include <string>
#include <vector>

/*
 * Supported logical data types for columns.
 *
 * Order is significant: it must match the TYPE_INFO table indexing.
 */

enum class DATA_TYPE : uint8_t {
	VARCHAR,
	FLOAT64,
	INT32,
	BOOL,
};

/*
 * Metadata describing each data type.
 *
 * fixed_size:
 *   - Size in bytes for fixed-width types
 *   - 0 for variable-length types (e.g., VARCHAR)
 *
 * is_variable:
 *   - Indicates whether the type requires runtime length handling
 */
struct TypeInfo {
	uint16_t fixed_size;
	bool     is_variable;
};

/*
 * Global type metadata table.
 *
 * Indexed by DATA_TYPE enum value.
 * Must remain consistent with enum ordering.
 */
static constexpr TypeInfo TYPE_INFO[]{{0, true},   // VARCHAR,
                                      {8, false},  // FLOAT64
                                      {4, false},  // INT32
                                      {1, false}}; // BOOL
/*
 * Column definition within a schema.
 *
 * type:
 *   Logical type of the column.
 *
 * max_size:
 *   Maximum allowed size for variable-length types (e.g., VARCHAR).
 *   Ignored for fixed-size types.
 */
struct Column {
  public:
	std::string name;
	DATA_TYPE   type;
	uint16_t    max_size;
	Column(std::string name, DATA_TYPE type, uint16_t size = 0)
	    : name(std::move(name)), type(type), max_size(size) {};
};

/*
 * Schema definition for a row.
 * Maintains an ordered list of columns describing
 * the layout and interpretation of row data.
 */

class Schema {
  public:
	uint64_t            id;
	std::string         name;
	std::vector<Column> columns;
	Schema() = default;
	Schema(uint64_t id, std::string name) : id(id), name(std::move(name)) {};
	Schema(std::string name, std::vector<Column>& columns)
	    : name(std::move(name)), columns(columns) {};
};

void serializeSchema(Schema& schema, Row& row);

Schema deserializeSchema(Row& row);

/*
 * Runtime representation of a variable-length string.
 *
 * str:
 *   Pointer to heap-allocated character buffer.
 *
 * size:
 *   Number of bytes in the string (excluding null terminator).
 *
 * Caller is responsible for memory management.
 */
struct VarChar {

	char*    str;
	uint16_t size;
	VarChar() = default;
	VarChar(char* str, uint16_t size) : str(str), size(size) {};
};

/*
 * Tagged union representing a column value at runtime.
 *
 * type:
 *   Indicates which union member is active.
 *
 * value:
 *   Stores the actual data corresponding to the type.
 *
 * Note:
 * - VARCHAR uses heap memory (char*), requiring explicit management.
 * - No automatic deep copy or destruction is implemented.
 */

struct ColumnValue {
	DATA_TYPE type;
	union {
		int     INT32;
		double  FLOAT64;
		bool    BOOL;
		VarChar VARCHAR;
	} value;

	ColumnValue(int value) : type(DATA_TYPE::INT32) {
		this->value.INT32 = value;
	}
	ColumnValue(double value) : type(DATA_TYPE::FLOAT64) {
		this->value.FLOAT64 = value;
	}
	ColumnValue(bool value) : type(DATA_TYPE::BOOL) {
		this->value.BOOL = value;
	}
	ColumnValue(const VarChar& value) : type(DATA_TYPE::VARCHAR) {
		this->value.VARCHAR = value;
	}
};

/*
 * Serialize a sequence of column values into a row buffer.
 *
 * Behavior:
 * - Writes values sequentially into free_row.row_ptr
 * - Fixed-size types are written directly
 * - VARCHAR is written as:
 *     [uint16_t length][data bytes]
 *
 * Requirements:
 * - values must match schema in size and type order
 * - free_row must have sufficient capacity
 *
 * Throws on:
 * - type mismatch
 * - buffer overflow
 */
void serializeRow(Schema& schema, std::vector<ColumnValue>& values, Row& free_row);

/*
 * Deserialize a row buffer into a sequence of column values.
 *
 * Behavior:
 * - Reads data sequentially according to schema
 * - Reconstructs ColumnValue objects
 * - Allocates memory for VARCHAR values
 *
 * Returns:
 * - Vector of reconstructed values
 *
 * Throws on:
 * - buffer overflow
 *
 * Notes:
 * - Caller is responsible for freeing VARCHAR memory
 */
std::vector<ColumnValue> deserializeRow(Schema& shema, Row& valid_row);

#endif
