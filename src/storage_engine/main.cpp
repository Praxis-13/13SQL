#include "row_storage.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <ostream>
#include <vector>
void hexDump(const void* data, size_t size) {
	const unsigned char* bytes = static_cast<const unsigned char*>(data);

	const size_t bytesPerLine = 16;

	for (size_t i = 0; i < size; i += bytesPerLine) {

		// Print offset
		std::cout << std::setw(8) << std::setfill('0') << std::hex << i << "  ";

		// Hex part
		for (size_t j = 0; j < bytesPerLine; j++) {
			if (i + j < size) {
				std::cout << std::setw(2) << std::setfill('0') << std::hex << (int)bytes[i + j]
				          << " ";
			} else {
				std::cout << "   ";
			}
		}

		std::cout << " ";

		// ASCII part
		for (size_t j = 0; j < bytesPerLine; j++) {
			if (i + j < size) {
				unsigned char c = bytes[i + j];
				if (c >= 32 && c <= 126)
					std::cout << c;
				else
					std::cout << '.';
			}
		}

		std::cout << std::dec << "\n";
	}
}
using namespace std;
int main() {
	size_t  size = 64;
	uint8_t buffer[size];
	memset(buffer, 0, size);
	vector<ColumnValue> values;
	Schema              schema;
	VarChar             v = {"ZZZZZZ", 6};
	schema.columns.emplace_back(Column(DATA_TYPE::VARCHAR));
	schema.columns.emplace_back(Column(DATA_TYPE::VARCHAR));
	schema.columns.emplace_back(Column(DATA_TYPE::BOOL, 1));
	schema.columns.emplace_back(Column(DATA_TYPE::BOOL, 1));
	schema.columns.emplace_back(Column(DATA_TYPE::INT32, 4));
	schema.columns.emplace_back(Column(DATA_TYPE::FLOAT64, 8));
	values.emplace_back(v);
	values.emplace_back(v);
	values.emplace_back((true));
	values.emplace_back((true));
	values.emplace_back((252645135));
	values.emplace_back((-11000.1));
	Row row;
	row.row_ptr  = buffer;
	row.row_size = size;
	serializeRow(schema, values, row);
	hexDump(buffer, 64);

	vector<ColumnValue> dvalues = deserializeRow(schema, row);
	cout << "size of values: " << dvalues.size() << '\n';
	for (auto& c : dvalues) {
		switch (c.type) {
		case DATA_TYPE::VARCHAR:
			cout << c.value.VARCHAR.str << '\n';
			break;
		case DATA_TYPE::INT32:
			cout << c.value.INT32 << '\n';
			break;
		case DATA_TYPE::FLOAT64:
			cout << c.value.FLOAT64 << '\n';
			break;
		case DATA_TYPE::BOOL:
			cout << c.value.BOOL << '\n';
			break;
		}
	}
	return 0;
}
