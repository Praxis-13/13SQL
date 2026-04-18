#include "row_storage_forma.h"

#include <cctype>  // For std::isprint
#include <iomanip> // <-- This is the missing piece that fixes your errors
#include <iostream>
#include <stdexcept>
#include <string>
#include <string> // For the std::string used in main()
using namespace std;
void hexDump(const void* addr, int len) {
	const unsigned char* p = reinterpret_cast<const unsigned char*>(addr);

	for (int i = 0; i < len; i += 16) {
		// 1. Print the offset/address
		std::cout << std::hex << std::setw(8) << std::setfill('0') << i << ": ";

		// 2. Print the hex values
		for (int j = 0; j < 16; j++) {
			if (i + j < len) {
				std::cout << std::hex << std::setw(2) << std::setfill('0')
				          << static_cast<int>(p[i + j]) << " ";
			} else {
				std::cout << "   "; // Extra space for padding
			}
		}

		std::cout << " ";

		// 3. Print the ASCII characters
		for (int j = 0; j < 16; j++) {
			if (i + j < len) {
				// If character is printable, show it; otherwise, show a dot
				std::cout << (std::isprint(p[i + j]) ? static_cast<char>(p[i + j]) : '.');
			}
		}

		std::cout << '\n';
	}
	// Reset stream state to decimal
	std::cout << std::dec << std::setfill(' ');
}
int main() {
	auto* pagePtr = new unsigned char[0x1000];
	memset(pagePtr, 0, 0xfff);
	PageHeader header;
	header.magic                  = 10;
	header.header_version         = 2;
	header.flags                  = 1234;
	header.table_id               = 11111;
	header.page_id                = 100;
	header.slot_end_offset        = sizeof(PageHeader);
	header.data_free_start_offset = 0xfff;
	Page          page(pagePtr, header);
	unsigned char row1[16] = {'o', 'u', 's', 's', 'a', 'm', 'a', '9',
	                          'e', 'r', '@', ':', 'm', 'a', 'i', 'l'};
	unsigned char row2[16] = {'M', 'o', 'o', 'o', 'o', 'o', 'o', 'o',
	                          'o', 'o', 'o', 'o', 'o', 'o', 'o', 'M'};
	try {
		for (int i = 0; i < 2000; i++)
			page.insertRow((unsigned char*)row1, sizeof(row1));
	} catch (std::runtime_error& e) {
		cout << e.what() << '\n';
	}
	try {
		page.updateRow(row2, 16, 30);
		page.updateRow(row2, 16, 60);
	} catch (std::runtime_error& e) {
		cout << e.what() << '\n';
	}
	//	hexDump(pagePtr, 0x1000);

	for (auto row : page) {

		for (int i = 0; i < row.row_size; i++)
			cout << row.row_ptr[i];
		cout << '\n';
	}

	delete[] pagePtr;
	return 0;
}
