#include "pager.hpp"
#include <cerrno>
#include <cstring>
#include <vector>

using namespace std;

namespace
{
	static const char* kOpenReadWriteBinaryMode = "read/write binary";
}

bool Pager::set_error(string* err, const string& message) {
	if (err != nullptr)
		*err = message;
	return false;
}

streamoff Pager::page_offset(uint32_t page_id) {
	return static_cast<streamoff>(page_id) *
	       static_cast<streamoff>(Pager::kPageSize);
}

Pager::Pager(const string& db_file_path)
    : db_file_path_(db_file_path), page_count_(0), is_open_(false) {
	string ignored_error;
	is_open_ = initialize_file_and_count(&ignored_error);
}

Pager::~Pager()
{
	if (file_.is_open()) {
		file_.flush();
		file_.close();
	}
}

bool Pager::is_open() const {
	return is_open_;
}

uint32_t Pager::page_count() const {
	return page_count_;
}

bool Pager::initialize_file_and_count(string* err)
{
	file_.open(db_file_path_.c_str(),
	           ios::in | ios::out | ios::binary);
	if (!file_.is_open()) {
		ofstream create_file(db_file_path_.c_str(),
		                          ios::out | ios::binary);
		if (!create_file.is_open()) {
			return set_error(err, "Pager: failed to create database file '" +
			                          db_file_path_ + "': " + strerror(errno));
		}
		create_file.close();
		file_.open(db_file_path_.c_str(),
		           ios::in | ios::out | ios::binary);
		if (!file_.is_open()) {
			return set_error(err, "Pager: failed to reopen database file '" +
			                          db_file_path_ + "' in " +
			                          kOpenReadWriteBinaryMode + " mode");
		}
	}
	file_.clear();
	file_.seekg(0, ios::end);
	if (!file_)
		return set_error(err, "Pager: failed to seek to file end");
	const streamoff size = file_.tellg();
	if (size < 0)
		return set_error(err, "Pager: failed to get database file size");
	if (size % static_cast<streamoff>(kPageSize) != 0) {
		return set_error(
		    err,
		    "Pager: database file is corrupted (size is not a multiple of page size)");
	}
	page_count_ = static_cast<uint32_t>(
	    size / static_cast<streamoff>(kPageSize));
	file_.clear();
	file_.seekg(0, ios::beg);
	file_.seekp(0, ios::beg);
	return true;
}

bool Pager::allocate_page(uint32_t& out_page_id, string* err) {
	if (!is_open_)
		return set_error(err, "Pager: database file is not open");
	out_page_id = page_count_;
	vector<char> zero_page(kPageSize, 0);
	file_.clear();
	file_.seekp(page_offset(out_page_id), ios::beg);
	if (!file_)
		return set_error(err, "Pager: failed to seek while allocating page");
	file_.write(zero_page.data(), static_cast<streamsize>(kPageSize));
	if (!file_)
		return set_error(err, "Pager: failed to write zero page during allocation");
	file_.flush();
	if (!file_)
		return set_error(err, "Pager: failed to flush file after page allocation");
	++page_count_;
	return true;
}

bool Pager::read_page(uint32_t page_id, void* out_buffer, string* err) {
	if (!is_open_)
		return set_error(err, "Pager: database file is not open");
	if (out_buffer == nullptr)
		return set_error(err, "Pager: read_page received null output buffer");
	if (page_id >= page_count_)
		return set_error(err, "Pager: read_page page_id out of range");
	file_.clear();
	file_.seekg(page_offset(page_id), ios::beg);
	if (!file_)
		return set_error(err, "Pager: failed to seek for read_page");
	file_.read(static_cast<char*>(out_buffer),
	           static_cast<streamsize>(kPageSize));
	if (file_.gcount() != static_cast<streamsize>(kPageSize) || !file_)
		return set_error(err, "Pager: failed to read full page from disk");
	return true;
}

bool Pager::write_page(uint32_t page_id, const void* buffer, string* err)
{
	if (!is_open_)
		return set_error(err, "Pager: database file is not open");
	if (buffer == nullptr)
		return set_error(err, "Pager: write_page received null input buffer");
	if (page_id > page_count_)
		return set_error(err, "Pager: write_page page_id creates a gap");
	file_.clear();
	file_.seekp(page_offset(page_id), ios::beg);
	if (!file_)
		return set_error(err, "Pager: failed to seek for write_page");
	file_.write(static_cast<const char*>(buffer),
	            static_cast<streamsize>(kPageSize));
	if (!file_)
		return set_error(err, "Pager: failed to write full page to disk");
	file_.flush();
	if (!file_)
		return set_error(err, "Pager: failed to flush file after write_page");
	if (page_id == page_count_)
		++page_count_;
	return true;
}
