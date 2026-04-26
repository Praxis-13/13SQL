/*
 * Top-level CLI entry point for 13SQL MVP.
 * Reads SQL from a file path (argv[1]) or stdin; tokenizes and parses to structured commands.
 * Prints one line per parsed command (no execution). Returns non-zero on parse or I/O errors.
 */

#include "13sql.hpp"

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

static void print_command(const ParsedCommand& cmd) {
	switch (cmd.type) {
	case CMD_CREATE_TABLE:
		std::cout << "CREATE_TABLE " << cmd.table_name << "\n";
		break;
	case CMD_INSERT_INTO:
		std::cout << "INSERT_INTO " << cmd.table_name << " (";
		for (std::size_t i = 0; i < cmd.values.size(); ++i) {
			if (i > 0)
				std::cout << ", ";
			std::cout << cmd.values[i];
		}
		std::cout << ")\n";
		break;
	case CMD_SELECT_FROM:
		std::cout << "SELECT_FROM " << cmd.table_name << "\n";
		break;
	}

	std::cout << "  tokens: [";
	for (std::size_t i = 0; i < cmd.tokens.size(); ++i) {
		if (i > 0)
			std::cout << ", ";
		std::cout << token_type_str(cmd.tokens[i].type) << "(\"" << cmd.tokens[i].value << "\")";
	}
	std::cout << "]\n";
}


int command_loop(void)
{
	std::cout<< "13DB: Release 0.0.1 - Development" << std::endl;
    std::cout<<"MVP Database\n" << std::endl;
	std::cout<< "Type \"exit;\" to quit\n" << std::endl;
	std::vector<ParsedCommand> commands;
    while (1)
    {
		std::cout<< "13SQL > ";
		try{
			commands = parse_sql_stdin_commands();
			for (const auto& cmd : commands)
				print_command(cmd);
		} catch (const SqlError& ex) {
			std::cerr << sql_error_type_string(ex.type) << " error";
			if (ex.line > 0)
				std::cerr << " (line " << ex.line << ")";

			std::cerr << ": " << ex.what() << '\n';
		}
    }
    return 0;
}

int main(int argc, char** argv) {
	try {
		std::vector<ParsedCommand> commands;

		if (argc > 1){
			commands = parse_sql_file_commands(argv[1]);
			for (const auto& cmd : commands)
				print_command(cmd);
		}else{
			command_loop();
		}

		return 0;
	} catch (const SqlError& ex) {
		std::cerr << sql_error_type_string(ex.type) << " error";
		if (ex.line > 0)
			std::cerr << " (line " << ex.line << ")";

		std::cerr << ": " << ex.what() << std::endl;
		return 1;
	} catch (const std::exception& ex) {
		std::cerr << "13sql error: " << ex.what() << std::endl;
		return 1;
	}
}




