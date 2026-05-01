#include "13sql.hpp"

int main() {
	const string db_path = "pager_test.db";
	string       err;

	Pager pager(db_path);
	if (!pager.is_open()) {
		cerr << "Failed to open pager: " << db_path << "\n";
		return 1;
	}

	// allocate one page
	uint32_t page_id = 0;
	if (!pager.allocate_page(page_id, &err)) {
		cerr << "allocate_page failed: " << err << "\n";
		return 1;
	}
	cout << "Allocated page_id=" << page_id << ", page_count=" << pager.page_count() << "\n";

	// write data to page
	array<uint8_t, Pager::kPageSize> write_buf{};
	string                           msg           = "Hello from pager page id : 0";
	auto                             expected_size = min(msg.size(), write_buf.size());
	auto copy_end = copy_n(msg.data(), expected_size, write_buf.begin());
	if (expected_size < write_buf.size())
		fill(copy_end, write_buf.end(), 0);
	if (!pager.write_page(page_id, write_buf.data(), &err)) {
		cerr << "write_page failed: " << err << "\n";
		return 1;
	}

	// imulate restart by reopening pager
	Pager pager2(db_path);
	if (!pager2.is_open()) {
		cerr << "Failed to reopen pager\n";
		return 1;
	}

	// read and verify persistence
	array<uint8_t, Pager::kPageSize> read_buf{};
	if (!pager2.read_page(page_id, read_buf.data(), &err)) {
		cerr << "read_page failed: " << err << "\n";
		return 1;
	}
	cout << "After restart page_count=" << pager2.page_count() << "\n";
	cout << "Read text: " << reinterpret_cast<const char*>(read_buf.data()) << "\n";
	return 0;
}
