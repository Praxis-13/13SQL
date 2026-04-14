/*
 * Top-level CLI entry point for 13SQL MVP.
 * Reads SQL from a file path (argv[1]) or stdin; tokenizes and parses to structured commands.
 * Prints one line per parsed command (no execution). Returns non-zero on parse or I/O errors.
 */

#include "13sql.h"

#include <exception>
#include <iostream>

static const char* sql_error_type_string(SqlErrorType type) {
	switch (type) {
	case SQL_ERROR_SYNTAX:
		return "syntax";
	case SQL_ERROR_UNSUPPORTED:
		return "unsupported";
	case SQL_ERROR_IO:
		return "io";
	default:
		return "internal";
	}
}

static const char* literal_tag_str(SqlLiteral::Tag tag) {
	return tag == SqlLiteral::LIT_INTEGER ? "int" : "str";
}

static void print_command(const SqlCommand& cmd) {
	switch (cmd.kind) {
	case SQL_CREATE_TABLE: {
		const auto& c = std::get<CreateTableCmd>(cmd.data);
		std::cout << "CREATE_TABLE " << c.table_name << "\n";
		break;
	}
	case SQL_INSERT: {
		const auto& c = std::get<InsertCmd>(cmd.data);
		std::cout << "INSERT_INTO " << c.table_name << " (";
		for (std::size_t i = 0; i < c.values.size(); ++i) {
			if (i > 0)
				std::cout << ", ";
			std::cout << literal_tag_str(c.values[i].tag) << ":" << c.values[i].value;
		}
		std::cout << ")\n";
		break;
	}
	case SQL_SELECT: {
		const auto& c = std::get<SelectCmd>(cmd.data);
		std::cout << "SELECT" << (c.select_all ? " *" : "") << " FROM " << c.table_name << "\n";
		break;
	}
	default:
		std::cout << "UNKNOWN_COMMAND\n";
		break;
	}
}

int main(int argc, char** argv) {
	try {
		std::vector<SqlCommand> commands;

		if (argc > 1)
			commands = parse_commands_file(argv[1]);
		else
			commands = parse_commands_stdin();

		for (const auto& cmd : commands)
			print_command(cmd);

		return 0;
	} catch (const SqlError& ex) {
		std::cerr << sql_error_type_string(ex.type) << " error";
		if (ex.line > 0)
			std::cerr << " (line " << ex.line << ")";

		std::cerr << ": " << ex.what() << '\n';
		return 1;
	} catch (const std::exception& ex) {
		std::cerr << "13sql error: " << ex.what() << '\n';
		return 1;
	}
}
