#include "row_storage.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

std::uint16_t row_size = 0xff;
uint8_t       buffer[0xff];

int main() {
	Row    row = {buffer, row_size};
	Schema schema;
	schema.columns.emplace_back((DATA_TYPE::INT32));
	schema.columns.emplace_back((DATA_TYPE::INT32));
	schema.columns.emplace_back((DATA_TYPE::BOOL));
	schema.columns.emplace_back((DATA_TYPE::BOOL));
	schema.columns.emplace_back((DATA_TYPE::BOOL));
	schema.columns.emplace_back((DATA_TYPE::BOOL));
	schema.columns.emplace_back((DATA_TYPE::FLOAT64));
	schema.columns.emplace_back((DATA_TYPE::VARCHAR));

	char str[8];
	std::strcpy(str, "oussama");
	VarChar                  var = VarChar(str, 8);
	std::vector<ColumnValue> values;
	values.emplace_back((2));
	values.emplace_back((1));
	values.emplace_back((true));
	values.emplace_back((false));
	values.emplace_back((false));
	values.emplace_back((true));
	values.emplace_back((1345.123456));
	values.emplace_back(var);
	serializeRow(schema, values, row);

	std::vector<ColumnValue> dvalues = deserializeRow(schema, row);
	for (auto& col : dvalues) {
		switch (col.type) {
		case DATA_TYPE::INT32:
			std::cout << col.value.INT32 << '\n';
			break;
		case DATA_TYPE::FLOAT64:
			std::cout << col.value.FLOAT64 << '\n';
			break;
		case DATA_TYPE::BOOL:
			std::cout << col.value.BOOL << '\n';
			break;
		case DATA_TYPE::VARCHAR:
			std::cout << col.value.VARCHAR.str << '\n';
			break;
		}
	}

	std::cout << 1345.123456 << '\n';
	return 0;
}
