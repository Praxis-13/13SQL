#ifndef PAGER_HPP
#define PAGER_HPP


#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <cerrno>
#include <cstring>
#include <vector>
#include <array>
#include <iostream>
#include <algorithm>

using namespace std;

namespace pager
{
	class Pager
	{
		public:
			static constexpr size_t kPageSize = 4096;
			explicit Pager(const string& db_file_path);
			~Pager();
			Pager(const Pager&)            = delete;
			Pager& operator=(const Pager&) = delete;
			Pager(Pager&&)            = delete;
			Pager& operator=(Pager&&) = delete;
			bool is_open() const;
			uint32_t page_count() const;
			bool allocate_page(uint32_t& out_page_id, string* err = nullptr);
			bool read_page(uint32_t page_id, void* out_buffer, string* err = nullptr);
			bool write_page(uint32_t page_id, const void* buffer, string* err = nullptr);
		private:
			fstream  file_;
			string   db_file_path_;
			uint32_t page_count_;
			bool          is_open_;
			static bool set_error(string* err, const string& message);
			bool initialize_file_and_count(string* err);
			static streamoff page_offset(uint32_t page_id);
	};
}

#endif
