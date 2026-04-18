#ifndef PAGER_HPP
#define PAGER_HPP

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>

class Pager
{
	public:
		static constexpr std::size_t kPageSize = 4096;
		explicit Pager(const std::string& db_file_path);
		~Pager();
		Pager(const Pager&)            = delete;
		Pager& operator=(const Pager&) = delete;
		Pager(Pager&&)            = delete;
		Pager& operator=(Pager&&) = delete;
		bool is_open() const;
		std::uint32_t page_count() const;
		bool allocate_page(std::uint32_t& out_page_id, std::string* err = nullptr);
		bool read_page(std::uint32_t page_id, void* out_buffer, std::string* err = nullptr);
		bool write_page(std::uint32_t page_id, const void* buffer, std::string* err = nullptr);
	private:
		std::fstream  file_;
		std::string   db_file_path_;
		std::uint32_t page_count_;
		bool          is_open_;
		static bool set_error(std::string* err, const std::string& message);
		bool initialize_file_and_count(std::string* err);
		static std::streamoff page_offset(std::uint32_t page_id);
};

#endif
