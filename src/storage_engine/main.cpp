#include "row_storage.hpp"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

void printMemory(const void* memory, size_t size) {
	// Cast to unsigned char* so we can iterate byte by byte safely
	const unsigned char* p = static_cast<const unsigned char*>(memory);

	// Number of bytes to print per line
	const size_t bytesPerLine = 16;

	// Save the original stream formatting flags so we don't mess up future couts
	std::ios_base::fmtflags oldFlags(std::cout.flags());

	for (size_t i = 0; i < size; i += bytesPerLine) {
		// 1. Print the memory address (Left side)
		std::cout << std::hex << std::setfill('0') << std::setw(sizeof(void*) * 2)
		          << reinterpret_cast<uintptr_t>(p + i) << "  ";

		// 2. Print the hex values (Middle)
		for (size_t j = 0; j < bytesPerLine; ++j) {
			if (i + j < size) {
				// Print the byte in hex
				std::cout << std::hex << std::setfill('0') << std::setw(2)
				          << static_cast<unsigned>(p[i + j]) << " ";
			} else {
				// If we ran out of bytes before the end of the line, print padding spaces
				std::cout << "   ";
			}

			// Add an extra space in the middle for readability (optional)
			if (j == 7)
				std::cout << " ";
		}

		std::cout << " |";

		// 3. Print the valid characters (Right side)
		for (size_t j = 0; j < bytesPerLine; ++j) {
			if (i + j < size) {
				unsigned char c = p[i + j];
				// Check if the character is printable ASCII
				if (std::isprint(c)) {
					std::cout << c;
				} else {
					// Print a dot for non-printable characters (like null terminators, newlines)
					std::cout << '.';
				}
			}
		}
		std::cout << "|" << std::endl;
	}

	// Restore the original stream formatting
	std::cout.flags(oldFlags);
}

std::uint16_t row_size = 0x100;
uint8_t       buffer[0x100];

std::ostream& operator<<(std::ostream& os, DATA_TYPE data) {
	switch (data) {
	case DATA_TYPE::INT32:
		std::cout << "INT32";
		break;
	case DATA_TYPE::FLOAT64:
		std::cout << "FLOAT64";
		break;
	case DATA_TYPE::BOOL:
		std::cout << "BOOL";
		break;
	case DATA_TYPE::VARCHAR:
		std::cout << "VARCHAR";
		break;
	default:
		std::cout << "UNKOWN";
		break;
	}
	return os;
}

int main() {
	Row    row = {buffer, row_size};
	Schema schema(100000, std::string("TABLE NAME"));
	schema.columns.emplace_back(std::string("name"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("age"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("salary"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("boss"), DATA_TYPE::FLOAT64);
	schema.columns.emplace_back(std::string("email"), DATA_TYPE::INT32);
	schema.columns.emplace_back(std::string("country"), DATA_TYPE::VARCHAR, 100);
	schema.columns.emplace_back(std::string("city"), DATA_TYPE::INT32);
	serializeSchema(schema, row);
	printMemory(row.row_ptr, row.row_size);

	Schema sche = deserializeSchema(row);

	std::cout << "\ntable id: " << sche.id << '\n';
	std::cout << "table name: " << sche.name << '\n';
	for (auto& col : sche.columns) {
		std::cout << "name: " << col.name << '\n';
		std::cout << "type: " << col.type << '\n';
		std::cout << "max size: " << col.max_size << '\n' << '\n';
	}

	return 0;
}
