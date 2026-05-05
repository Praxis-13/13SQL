#include "row_storage.hpp"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

std::uint16_t row_size = 0xff;
uint8_t       buffer[0xff];

int main() {
	Row    row = {buffer, row_size};
	Schema schema(std::string("users"));
	schema.columns.emplace_back(std::string("t1"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("t2"), DATA_TYPE::BOOL);
	schema.columns.emplace_back(std::string("name"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("age"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("salary"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("boss"), DATA_TYPE::FLOAT64);
	schema.columns.emplace_back(std::string("email"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("country"), DATA_TYPE::VARCHAR);
	schema.columns.emplace_back(std::string("city"), DATA_TYPE::INT32);

	return 0;
}
