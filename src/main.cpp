/*
 * Top-level CLI entry point for 13SQL MVP.
 * Reads SQL from a file path, from piped stdin (non-TTY), or interactively; parses to SqlCommand.
 * Default: one summary line per command; `-v`/`--verbose` adds line, tokens, and AST. Use `-h`/`--help` for usage.
 * Returns non-zero on parse or I/O errors.
 */

#include "13sql.hpp"

#include <cctype>
#include <exception>
#include <iostream>
#include <string>
#include <unistd.h>

/*
 * Writes usage, run modes, flags, and examples to os (stdout for --help, stderr on errors).
 * prog should be argv[0] (how the binary was invoked); falls back to "13sql" if null/empty.
 */
static void print_help(std::ostream& os, const char* prog) {
	const char* p = (prog && prog[0]) ? prog : "13sql";
	os << "13sql - SQL parser (MVP)\n\n"
	   << "Usage:\n  " << p << " [options] [FILE.sql]\n\n"
	   << "Options:\n"
	   << "  -h, --help          Show this help and exit.\n"
	   << "  -v, --verbose       For each statement: source line, token stream, summary line, AST.\n"
	   << "                      With FILE: read that file. Without FILE: SQL must be piped on stdin.\n\n"
	   << "Interactive REPL meta-commands:\n"
	   << "  help, --help, -h    Print this help.\n\n"
	   << "Examples:\n"
	   << "  " << p << " script.sql\n"
	   << "  " << p << " -v script.sql\n";
}

static bool arg_is_help(const char* a) {
	return a && (std::string(a) == "-h" || std::string(a) == "--help");
}

static bool arg_is_verbose(const char* a) {
	return a && (std::string(a) == "-v" || std::string(a) == "--verbose");
}

/*
 * Returns true if trimmed input is a REPL help request (case-insensitive "help", or -h/--help).
 */
static bool repl_line_requests_help(const std::string& trimmed) {
	if (trimmed.empty())
		return false;
	if (trimmed == "-h" || trimmed == "--help")
		return true;
	std::string low;
	low.reserve(trimmed.size());
	for (unsigned char c : trimmed)
		low.push_back(static_cast<char>(std::tolower(c)));
	return low == "help";
}

/*
 * Prints the token stream as TYPE:value pairs (lexer output for one statement).
 * Emits a single line prefixed with "Tokens: ".
 */
static void print_tokens_line(const SqlCommand& cmd) {
	std::cout << "Tokens:";
	for (std::size_t i = 0; i < cmd.tokens.size(); ++i) {
		std::cout << (i == 0 ? ' ' : ' ');
		const Token& t = cmd.tokens[i];
		std::cout << "[" << token_type_str(t.type) << ": " << t.value << " ]";
	}
	std::cout << '\n';
}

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


/*
 * Interactive read-eval-print loop: parses one line per input as SQL; handles exit, help, and errors.
 * prog is argv[0] for help text (invocation name).
 */
int command_loop(const char* prog) {
	std::cout << "13DB: Release 0.0.1 - Development" << std::endl;
	std::cout << "MVP Database\n" << std::endl;
	std::cout << "Type \"help\" for usage, \"exit;\" to quit\n" << std::endl;
	std::vector<SqlCommand> commands;
	while (1) {
		std::cout << "13SQL > ";
		std::string line;
		if (!std::getline(std::cin, line))
			break;

		std::string trimmed = line;
		std::size_t start = 0;
		while (start < trimmed.size() && std::isspace(static_cast<unsigned char>(trimmed[start])))
			++start;
		trimmed = trimmed.substr(start);

		if (repl_line_requests_help(trimmed)) {
			print_help(std::cout, prog);
			continue;
		}

		if (!trimmed.empty()) {
			std::string cmd_start = trimmed.substr(0, 4);
			if (cmd_start == "exit" || cmd_start == "EXIT")
				break;
		}

		try {
			std::istringstream iss(line);
			commands = parse_commands(iss);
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
		std::vector<SqlCommand> commands;

		bool        verbose   = false;
		bool        want_help = false;
		const char* path      = nullptr;

		for (int i = 1; i < argc; ++i) {
			if (arg_is_help(argv[i])) {
				want_help = true;
				continue;
			}
			if (arg_is_verbose(argv[i])) {
				verbose = true;
				continue;
			}
			if (argv[i][0] == '-') {
				std::cerr << "Unknown option: " << argv[i] << '\n';
				print_help(std::cerr, argv[0]);
				return 1;
			}
			if (path) {
				std::cerr << "Unexpected argument: " << argv[i] << '\n';
				print_help(std::cerr, argv[0]);
				return 1;
			}
			path = argv[i];
		}

		if (want_help) {
			print_help(std::cout, argv[0]);
			return 0;
		}

		if (verbose && !path && isatty(STDIN_FILENO)) {
			std::cerr << "13sql: --verbose requires a FILE or piped stdin.\n";
			print_help(std::cerr, argv[0]);
			return 1;
		}

		auto dump_commands = [&]() {
			for (const auto& cmd : commands) {
				if (verbose) {
					std::cout << "Line " << cmd.line << ": " << cmd.source << ";\n";
					print_tokens_line(cmd);
				}
				print_command(cmd);
				if (verbose) {
					std::cout << "AST:\n";
					print_ast(cmd.ast.get());
					std::cout << '\n';
				}
			}
		};

		if (path) {
			commands = parse_commands_file(path);
			dump_commands();
		} else if (!isatty(STDIN_FILENO)) {
			commands = parse_commands(std::cin);
			dump_commands();
		} else {
			command_loop(argv[0]);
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

