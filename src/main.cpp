/*
 * Top-level CLI entry point for 13SQL MVP.
 * Reads SQL from a file path, from piped stdin (non-TTY), or interactively; parses to SqlCommand.
 * Default: one summary line per command; `-v`/`--verbose` adds line, tokens, and AST. Use
 * `-h`/`--help` for usage. Returns non-zero on parse or I/O errors.
 */

#include "13sql.hpp"
#include "include/catalog/catalog.h"
#include "planner/query_planner.h"
#include "executor/executor.hpp"

#include <algorithm>
#include <cctype>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

/////
#include "cli/linenoise.h"

#include <cstdlib>
#include <sstream>
#include <vector>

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
	   << "  -v, --verbose       For each statement: source line, token stream, summary line, "
	      "AST.\n"
	   << "                      With FILE: read that file. Without FILE: SQL must be piped on "
	      "stdin.\n\n"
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
	case SQL_SHOW: {
		const auto& c = std::get<ShowCmd>(cmd.data);
		if (c.show_tables) {
			std::cout << "SHOW TABLES\n";
		} else {
			std::cout << "SHOW TABLE " << c.table_name << "\n";
		}
		break;
	}
	default:
		std::cout << "UNKNOWN_COMMAND\n";
		break;
	}
}

static void PrintTable(const std::vector<std::string>&              headers,
                       const std::vector<std::vector<std::string>>& rows) {
	if (headers.empty())
		return;
	
	std::vector<size_t> widths(headers.size());
	for (size_t i = 0; i < headers.size(); ++i)
		widths[i] = headers[i].size();

	for (const auto& row : rows) {
		for (size_t i = 0; i < row.size() && i < widths.size(); ++i) {
			widths[i] = std::max(widths[i], row[i].size());
		}
	}

	auto print_separator = [&]() {
		std::cout << "+";
		for (auto w : widths) {
			std::cout << std::string(w + 2, '-') << "+";
		}
		std::cout << "\n";
	};

	print_separator();
	std::cout << "|";
	for (size_t i = 0; i < headers.size(); ++i) {
		std::cout << " " << std::left << std::setw(widths[i]) << headers[i] << " |";
	}
	std::cout << "\n";
	print_separator();

	for (const auto& row : rows) {
		std::cout << "|";
		for (size_t i = 0; i < widths.size(); ++i) {
			std::string val = (i < row.size()) ? row[i] : "";
			std::cout << " " << std::left << std::setw(widths[i]) << val << " |";
		}
		std::cout << "\n";
	}
	if (!rows.empty())
		print_separator();
}

/*
 * Interactive read-eval-print loop: parses one line per input as SQL; handles exit, help, and
 * errors. prog is argv[0] for help text (invocation name).
 */
static std::string history_path() {
	const char* home = std::getenv("HOME");

	if (home == nullptr)
		return ".13sql_history";

	return std::string(home) + "/.13sql_history";
}

static void clear_screen() {
	std::cout << "\033[2J\033[H";
	std::cout.flush();
}

static std::string strip(const std::string& str) {
	std::size_t start = 0;
	std::size_t end   = str.size();

	while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
		++start;
	}

	while (end > start && std::isspace(static_cast<unsigned char>(str[end - 1]))) {
		--end;
	}

	return str.substr(start, end - start);
}

static std::string to_lower(std::string str) {
	for (char& c : str) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}
	return str;
}

static std::string history_entry(std::string query) {
	for (char& c : query) {
		if (c == '\n' || c == '\r')
			c = ' ';
	}

	return strip(query);
}

static void save_history_command(const std::string& hist_file, const std::string& command) {
	std::string entry = strip(command);

	if (!entry.empty()) {
		linenoiseHistoryAdd(entry.c_str());
		linenoiseHistorySave(hist_file.c_str());
	}
}

static void ExecutePlan(catalog::DiskCatalog& catalog, planner::AbstractPlanNode* plan) {
	executar::Executor executor(&catalog, "./data");
	if (plan->GetType() == planner::PlanNodeType::INSERT) {
		auto result = executor.Execute(plan);
		(void)result;
		std::cout << "INSERT 0 1\n";
	} else if (plan->GetType() == planner::PlanNodeType::PROJECT) {
		auto result = executor.Execute(plan);
		
		std::vector<std::vector<std::string>> string_rows;
		for (const auto& row : result.rows) {
			std::vector<std::string> string_row;
			for (const auto& val : row) {
				if (val.type == DATA_TYPE::INT32) {
					string_row.push_back(std::to_string(val.value.INT32));
				} else if (val.type == DATA_TYPE::BOOL) {
					string_row.push_back(val.value.BOOL ? "true" : "false");
				} else if (val.type == DATA_TYPE::VARCHAR) {
					string_row.push_back(std::string(val.value.VARCHAR.str, val.value.VARCHAR.size));
				} else if (val.type == DATA_TYPE::FLOAT64) {
					string_row.push_back(std::to_string(val.value.FLOAT64));
				}
			}
			string_rows.push_back(string_row);
		}
		PrintTable(result.column_names, string_rows);
	} else {
		throw std::runtime_error("Unsupported plan type for executor");
	}
}

int command_loop(const char* prog, catalog::DiskCatalog& catalog, planner::QueryPlanner& planner) {
	std::cout << "13DB: Release 0.0.1 - Development" << std::endl;
	std::cout << "MVP Database\n" << std::endl;
	std::cout << "Type \".help\" for usage, \".exit\" to quit\n" << std::endl;

	std::vector<SqlCommand> commands;
	std::string             sql_buffer;
	std::string             hist_file = history_path();

	linenoiseHistorySetMaxLen(1000);
	linenoiseHistoryLoad(hist_file.c_str());

	while (true) {
		const std::string prompt = sql_buffer.empty() ? "13SQL > " : "       > ";

		char* raw = linenoise(prompt.c_str());

		if (raw == nullptr)
			break;

		std::string line(raw);
		linenoiseFree(raw);

		std::string trimmed = strip(line);
		std::string command = to_lower(trimmed);

		if (trimmed.empty())
			continue;

		if (sql_buffer.empty()) {
			if (command == "exit" || command == "quit" || command == "exit;" ||
			    command == "quit;" || command == ".exit" || command == ".quit") {
				break;
			}

			if (command == "help" || command == ".help" || repl_line_requests_help(command)) {
				save_history_command(hist_file, trimmed);
				print_help(std::cout, prog);
				continue;
			}

			if (command == "clear" || command == "clear;" || command == ".clear") {
				save_history_command(hist_file, trimmed);
				clear_screen();
				continue;
			}

			if (command == ".tables") {
				save_history_command(hist_file, trimmed);

				auto                                  tables  = catalog.GetTableNames();
				std::vector<std::string>              headers = {"Table Name"};
				std::vector<std::vector<std::string>> rows;

				for (const auto& table : tables) {
					rows.push_back({table});
				}

				PrintTable(headers, rows);
				continue;
			}

			if (command.rfind(".schema", 0) == 0) {
				save_history_command(hist_file, trimmed);

				std::istringstream schema_stream(trimmed);
				std::string        dot_command;
				std::string        table_name;

				schema_stream >> dot_command >> table_name;

				if (table_name.empty()) {
					std::cerr << "Error: usage is .schema <table_name>\n";
					continue;
				}

				try {
					auto schema = catalog.GetTableSchema(table_name);

					std::vector<std::string>              headers = {"Column Name", "Type", "Size"};
					std::vector<std::vector<std::string>> rows;

					for (const auto& col : schema->GetColumns()) {
						rows.push_back({col.name, catalog::DataTypeToString(col.type),
						                std::to_string(col.size)});
					}

					PrintTable(headers, rows);
				} catch (const std::exception& e) {
					std::cerr << "Catalog Error: " << e.what() << "\n";
				}

				continue;
			}
		}

		sql_buffer += line;
		sql_buffer += '\n';

		if (sql_buffer.find(';') == std::string::npos)
			continue;

		std::string full_query = history_entry(sql_buffer);

		if (!full_query.empty()) {
			linenoiseHistoryAdd(full_query.c_str());
			linenoiseHistorySave(hist_file.c_str());
		}

		try {
			std::istringstream iss(sql_buffer);
			commands = parse_commands(iss);
			for (const auto& cmd : commands) {
				print_command(cmd);

				if (cmd.ast) {
					try {
						auto plan = planner.Plan(*cmd.ast);

						if (plan->GetType() == planner::PlanNodeType::CREATE_TABLE) {
							auto create_plan =
							    static_cast<planner::CreateTablePlanNode*>(plan.get());

							catalog.CreateTable(create_plan->GetTableName(),
							                    create_plan->GetColumns());

							std::cout << "Table '" << create_plan->GetTableName()
							          << "' created successfully.\n";
						} else if (plan->GetType() == planner::PlanNodeType::SHOW) {
							auto show_plan = static_cast<planner::ShowPlanNode*>(plan.get());

							if (show_plan->IsShowTables()) {
								auto tables = catalog.GetTableNames();

								std::vector<std::string>              headers = {"Table Name"};
								std::vector<std::vector<std::string>> rows;

								for (const auto& table : tables) {
									rows.push_back({table});
								}

								PrintTable(headers, rows);
							} else {
								auto schema = catalog.GetTableSchema(show_plan->GetTableName());

								std::vector<std::string> headers = {"Column Name", "Type", "Size"};

								std::vector<std::vector<std::string>> rows;

								for (const auto& col : schema->GetColumns()) {
									rows.push_back({col.name, catalog::DataTypeToString(col.type),
									                std::to_string(col.size)});
								}

								PrintTable(headers, rows);
							}
						} else if (plan->GetType() == planner::PlanNodeType::INSERT || plan->GetType() == planner::PlanNodeType::PROJECT) {
							ExecutePlan(catalog, plan.get());
						} else {
							std::cout << "Planned execution for node type: "
							          << static_cast<int>(plan->GetType()) << "\n";
						}
					} catch (const std::exception& e) {
						std::cerr << "Planner/Catalog Error: " << e.what() << "\n";
					}
				}
			}
		} catch (const SqlError& ex) {
			std::cerr << sql_error_type_string(ex.type) << " error";

			if (ex.line > 0)
				std::cerr << " (line " << ex.line << ")";

			std::cerr << ": " << ex.what() << '\n';
		}

		sql_buffer.clear();
	}

	return 0;
}
int main(int argc, char** argv) {
	// Create data directory
	struct stat st;
	if (stat("./data", &st) == -1) {
		mkdir("./data", 0700);
	}
	catalog::DiskCatalog  catalog("./data");
	planner::QueryPlanner planner(&catalog);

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
				if (cmd.ast) {
					try {
						auto plan = planner.Plan(*cmd.ast);
						if (plan->GetType() == planner::PlanNodeType::CREATE_TABLE) {
							auto create_plan =
							    static_cast<planner::CreateTablePlanNode*>(plan.get());
							catalog.CreateTable(create_plan->GetTableName(),
							                    create_plan->GetColumns());
							std::cout << "Table '" << create_plan->GetTableName()
							          << "' created successfully.\n";
						} else if (plan->GetType() == planner::PlanNodeType::SHOW) {
							auto show_plan = static_cast<planner::ShowPlanNode*>(plan.get());
							if (show_plan->IsShowTables()) {
								auto                     tables  = catalog.GetTableNames();
								std::vector<std::string> headers = {"Table Name"};
								std::vector<std::vector<std::string>> rows;
								for (const auto& t : tables)
									rows.push_back({t});
								PrintTable(headers, rows);
							} else {
								auto schema = catalog.GetTableSchema(show_plan->GetTableName());
								std::vector<std::string> headers = {"Column Name", "Type", "Size"};
								std::vector<std::vector<std::string>> rows;
								for (const auto& col : schema->GetColumns()) {
									rows.push_back({col.name, catalog::DataTypeToString(col.type),
									                std::to_string(col.size)});
								}
								PrintTable(headers, rows);
							}
						} else if (plan->GetType() == planner::PlanNodeType::INSERT || plan->GetType() == planner::PlanNodeType::PROJECT) {
							ExecutePlan(catalog, plan.get());
						} else {
							std::cout << "Planned execution for node type: "
							          << static_cast<int>(plan->GetType()) << "\n";
						}
					} catch (const std::exception& e) {
						std::cerr << "Planner/Catalog Error: " << e.what() << "\n";
					}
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
			command_loop(argv[0], catalog, planner);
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
