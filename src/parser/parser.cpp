#include "parser.h"
/* tokenizer.h and sql_keywords.h are pulled in transitively via parser.h → ast.h */

/* Token-based command parser (file scope so parse_statement can call parse_tokens). */

static void expect_keyword(const std::vector<Token>& tokens, std::size_t& pos, int line,
                           const std::string& kw) {
	if (pos >= tokens.size())
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected keyword '" + kw + "'.");
	if (tokens[pos].type != TOKEN_KEYWORD || tokens[pos].value != kw)
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected keyword '" + kw + "'.");
	++pos;
}

static void expect_symbol(const std::vector<Token>& tokens, std::size_t& pos, int line, char sym) {
	if (pos >= tokens.size())
		throw SqlError(SQL_ERROR_SYNTAX, line, std::string("Expected '") + sym + "'.");
	if (tokens[pos].type != TOKEN_SYMBOL || tokens[pos].value.size() != 1 ||
	    tokens[pos].value[0] != sym)
		throw SqlError(SQL_ERROR_SYNTAX, line, std::string("Expected '") + sym + "'.");
	++pos;
}

static std::string expect_identifier(const std::vector<Token>& tokens, std::size_t& pos, int line) {
	if (pos >= tokens.size())
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected table or identifier.");
	if (tokens[pos].type != TOKEN_IDENTIFIER)
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected identifier.");
	std::string v = tokens[pos].value;
	++pos;
	return v;
}

static std::string expect_literal(const std::vector<Token>& tokens, std::size_t& pos, int line) {
	if (pos >= tokens.size())
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected literal value.");
	if (tokens[pos].type != TOKEN_LITERAL_INT && tokens[pos].type != TOKEN_LITERAL_STRING)
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected literal value.");
	std::string v = tokens[pos].value;
	++pos;
	return v;
}

static ParsedCommand parse_tokens(const std::vector<Token>& tokens, std::size_t& pos, int line) {
	if (pos >= tokens.size())
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected command (CREATE, INSERT, or SELECT).");

	if (tokens[pos].type != TOKEN_KEYWORD)
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected command (CREATE, INSERT, or SELECT).");

	const std::string& kw = tokens[pos].value;

	if (kw == SQL::Keywords::CREATE) {
		expect_keyword(tokens, pos, line, SQL::Keywords::CREATE);
		expect_keyword(tokens, pos, line, SQL::Keywords::TABLE);
		std::string table = expect_identifier(tokens, pos, line);
		expect_symbol(tokens, pos, line, ';');
		ParsedCommand cmd = {};
		cmd.type          = CMD_CREATE_TABLE;
		cmd.table_name    = table;
		return cmd;
	}

	if (kw == SQL::Keywords::INSERT) {
		expect_keyword(tokens, pos, line, SQL::Keywords::INSERT);
		expect_keyword(tokens, pos, line, SQL::Keywords::INTO);
		std::string table = expect_identifier(tokens, pos, line);
		expect_keyword(tokens, pos, line, SQL::Keywords::VALUES);
		expect_symbol(tokens, pos, line, '(');
		std::vector<std::string> values;
		values.push_back(expect_literal(tokens, pos, line));
		while (pos < tokens.size() && tokens[pos].type == TOKEN_SYMBOL &&
		       tokens[pos].value == ",") {
			++pos;
			values.push_back(expect_literal(tokens, pos, line));
		}
		expect_symbol(tokens, pos, line, ')');
		expect_symbol(tokens, pos, line, ';');
		ParsedCommand cmd = {};
		cmd.type          = CMD_INSERT_INTO;
		cmd.table_name    = table;
		cmd.values        = values;
		return cmd;
	}

	if (kw == SQL::Keywords::SELECT) {
		expect_keyword(tokens, pos, line, SQL::Keywords::SELECT);
		expect_symbol(tokens, pos, line, '*');
		expect_keyword(tokens, pos, line, SQL::Keywords::FROM);
		std::string table = expect_identifier(tokens, pos, line);
		expect_symbol(tokens, pos, line, ';');
		ParsedCommand cmd = {};
		cmd.type          = CMD_SELECT_FROM;
		cmd.table_name    = table;
		return cmd;
	}

	throw SqlError(SQL_ERROR_UNSUPPORTED, line,
	               "Unsupported command. Allowed: CREATE TABLE, INSERT INTO ... VALUES (...), "
	               "SELECT * FROM ...");
}

/* Builds an SqlCommand (AST-lite) directly from a token stream.
 * Input: token list, mutable position cursor, 1-based line; Output: SqlCommand.
 * Reuses the same expect_* helpers as parse_tokens; preserves literal type info. */
static SqlCommand parse_tokens_cmd(const std::vector<Token>& tokens, std::size_t& pos, int line) {
	if (pos >= tokens.size() || tokens[pos].type != TOKEN_KEYWORD)
		throw SqlError(SQL_ERROR_SYNTAX, line, "Expected command (CREATE, INSERT, or SELECT).");

	const std::string& kw = tokens[pos].value;

	if (kw == SQL::Keywords::CREATE) {
		expect_keyword(tokens, pos, line, SQL::Keywords::CREATE);
		expect_keyword(tokens, pos, line, SQL::Keywords::TABLE);
		std::string table = expect_identifier(tokens, pos, line);
		expect_symbol(tokens, pos, line, ';');
		return SqlCommand{SQL_CREATE_TABLE, CreateTableCmd{table}, {}};
	}

	if (kw == SQL::Keywords::INSERT) {
		expect_keyword(tokens, pos, line, SQL::Keywords::INSERT);
		expect_keyword(tokens, pos, line, SQL::Keywords::INTO);
		std::string table = expect_identifier(tokens, pos, line);
		expect_keyword(tokens, pos, line, SQL::Keywords::VALUES);
		expect_symbol(tokens, pos, line, '(');

		std::vector<SqlLiteral> values;
		auto                    push_literal = [&]() {
            if (pos >= tokens.size())
                throw SqlError(SQL_ERROR_SYNTAX, line, "Expected literal value.");
            const Token& tok = tokens[pos];
            if (tok.type == TOKEN_LITERAL_INT)
                values.push_back(SqlLiteral{SqlLiteral::LIT_INTEGER, tok.value});
            else if (tok.type == TOKEN_LITERAL_STRING)
                values.push_back(SqlLiteral{SqlLiteral::LIT_STRING, tok.value});
            else
                throw SqlError(SQL_ERROR_SYNTAX, line, "Expected literal value.");
            ++pos;
		};

		push_literal();
		while (pos < tokens.size() && tokens[pos].type == TOKEN_SYMBOL &&
		       tokens[pos].value == ",") {
			++pos;
			push_literal();
		}

		expect_symbol(tokens, pos, line, ')');
		expect_symbol(tokens, pos, line, ';');
		return SqlCommand{SQL_INSERT, InsertCmd{table, std::move(values)}, {}};
	}

	if (kw == SQL::Keywords::SELECT) {
		expect_keyword(tokens, pos, line, SQL::Keywords::SELECT);
		expect_symbol(tokens, pos, line, '*');
		expect_keyword(tokens, pos, line, SQL::Keywords::FROM);
		std::string table = expect_identifier(tokens, pos, line);
		expect_symbol(tokens, pos, line, ';');
		return SqlCommand{SQL_SELECT, SelectCmd{table, true}, {}};
	}

	throw SqlError(SQL_ERROR_UNSUPPORTED, line,
	               "Unsupported command. Allowed: CREATE TABLE, INSERT INTO ... VALUES (...), "
	               "SELECT * FROM ...");
}

namespace {

// Trims leading and trailing ASCII whitespace from a string.
// Input: arbitrary string; Output: substring view with outer whitespace removed.
// Assumes standard space-like characters only; no locale-specific handling.
static std::string trim(const std::string& s) {
	std::size_t start = 0;
	while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
		++start;

	std::size_t end = s.size();
	while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
		--end;

	return s.substr(start, end - start);
}

typedef struct StatementSpan {
	std::string stmt;
	int         start_line;
} StatementSpan;

static void append_space(std::string& s) {
	if (!s.empty() && s.back() != ' ') {
		s.push_back(' ');
	}
}

// Splits raw SQL text into statements and tracks the 1-based start line for each statement.
// Input: full SQL text; Output: vector of (statement, start_line) pairs, each statement ending with
// ';'. Supports SQL comments (-- line, /* block */). Throws SqlError(SQL_ERROR_SYNTAX, line, ...)
// on unterminated comments or statements.
static std::vector<StatementSpan> split_statements(const std::string& sql) {
	std::vector<StatementSpan> result;
	std::string                current;
	int                        line            = 1;
	int                        stmt_start_line = 1;
	bool                       in_stmt         = false;

	enum class CommentState { None, Line, Block };

	CommentState comment_state      = CommentState::None;
	int          comment_start_line = 0;

	for (std::size_t i = 0; i < sql.size(); ++i) {
		const char ch   = sql[i];
		const char next = (i + 1 < sql.size()) ? sql[i + 1] : '\0';

		if (ch == '\n')
			++line;

		if (comment_state == CommentState::Line) {
			if (ch == '\n') {
				comment_state = CommentState::None;
			}
			continue;
		}

		if (comment_state == CommentState::Block) {
			if (ch == '*' && next == '/') {
				comment_state = CommentState::None;
				++i;
			}
			continue;
		}

		if (ch == '-' && next == '-') {
			comment_state      = CommentState::Line;
			comment_start_line = line;
			++i;
			if (in_stmt) {
				append_space(current);
			}
			continue;
		}

		if (ch == '/' && next == '*') {
			comment_state      = CommentState::Block;
			comment_start_line = line;
			++i;
			if (in_stmt) {
				append_space(current);
			}
			continue;
		}

		if (!in_stmt) {
			if (ch == ';')
				continue;
			if (std::isspace(static_cast<unsigned char>(ch)))
				continue;

			in_stmt         = true;
			stmt_start_line = line;
		}

		if (ch == ';') {
			const std::string trimmed = trim(current);
			if (!trimmed.empty())
				result.push_back(StatementSpan{trimmed + ";", stmt_start_line});

			current.clear();
			in_stmt = false;
			continue;
		}

		if (std::isspace(static_cast<unsigned char>(ch)))
			append_space(current);
		else
			current.push_back(ch);
	}

	if (comment_state == CommentState::Block)
		throw SqlError(SQL_ERROR_SYNTAX, comment_start_line,
		               "Unterminated block comment '/* ... */'.");

	if (!trim(current).empty())
		throw SqlError(SQL_ERROR_SYNTAX, stmt_start_line,
		               "Incomplete statement: missing terminating ';'.");

	return result;
}

// Returns true if s starts with prefix, case-insensitive.
static bool starts_with_icase(const std::string& s, const std::string& prefix) {
	if (s.size() < prefix.size())
		return false;

	for (std::size_t i = 0; i < prefix.size(); ++i) {
		if (std::tolower(static_cast<unsigned char>(s[i])) !=
		    std::tolower(static_cast<unsigned char>(prefix[i])))
			return false;
	}
	return true;
}

// Validates that the statement matches one of the supported MVP forms.
// Input: single SQL statement (already trimmed) ending with ';'; Output: same string if valid.
// Throws SqlError with SQL_ERROR_SYNTAX or SQL_ERROR_UNSUPPORTED.
static std::string validate_statement(const std::string& stmt) {
	/*
	 * This layer validates only:
	 * - statement termination and splitting (handled by split_statements)
	 * - statement kind (CREATE / INSERT / SELECT)
	 *
	 * Token order and deeper syntax (table name validity, VALUES shape, etc.) is deferred to
	 * tokenizer/AST stages.
	 */
	if (starts_with_icase(stmt, "CREATE") || starts_with_icase(stmt, "INSERT") ||
	    starts_with_icase(stmt, "SELECT"))

		return stmt;

	throw SqlError(SQL_ERROR_UNSUPPORTED, 0,
	               "Unsupported SQL for MVP. Allowed: CREATE TABLE <name>; "
	               "INSERT INTO <name> VALUES (...); SELECT * FROM <name>;");
}

// Reads an entire input stream into a string buffer.
// Input: open std::istream; Output: string containing all characters until EOF.
// Assumes the stream is in a good state before calling.
static std::string read_all(std::istream& in) {
	std::ostringstream oss;
	oss << in.rdbuf();
	return oss.str();
}
// Reads input line into a string buffer.
// Input: open std::istream; Output: string containing all characters until \n.
// Assumes the stream is in a good state before calling.
static std::string read_line(std::istream& in) {
    std::string line;
    std::getline(in, line);
    return line;
}

static std::vector<ParsedCommand> parse_sql_line_commands_impl(std::istream& in) {
	const std::string sql   = read_line(in);
	const auto        spans = split_statements(sql);

	std::vector<ParsedCommand> commands;
	commands.reserve(spans.size());

	for (const auto& span : spans) {
		std::string stmt = trim(span.stmt);
		if (stmt.empty() || stmt.back() != ';')
			continue;

		if (starts_with_icase(stmt, "EXIT"))
			std::exit(0);
		
		if (!starts_with_icase(stmt, "CREATE") && !starts_with_icase(stmt, "INSERT") &&
		    !starts_with_icase(stmt, "SELECT"))
			throw SqlError(SQL_ERROR_UNSUPPORTED, span.start_line, "Unsupported command for MVP.");


		commands.push_back(::parse_statement(span.stmt, span.start_line));
	}

	return commands;
}
static std::vector<ParsedCommand> parse_sql_stream_commands_impl(std::istream& in) {
	const std::string sql   = read_all(in);
	const auto        spans = split_statements(sql);

	std::vector<ParsedCommand> commands;
	commands.reserve(spans.size());

	for (const auto& span : spans) {
		std::string stmt = trim(span.stmt);
		if (stmt.empty() || stmt.back() != ';')
			continue;
		if (!starts_with_icase(stmt, "CREATE") && !starts_with_icase(stmt, "INSERT") &&
		    !starts_with_icase(stmt, "SELECT"))
			throw SqlError(SQL_ERROR_UNSUPPORTED, span.start_line, "Unsupported command for MVP.");

		commands.push_back(::parse_statement(span.stmt, span.start_line));
	}

	return commands;
}

} // namespace

// Parses SQL statements from a generic input stream into a list of normalized statement strings.
// Input: std::istream containing one or more SQL statements; Output: vector of statements (each
// ending with ';'). Throws std::runtime_error on invalid or unsupported syntax, or unterminated
// statements.
std::vector<std::string> parse_sql_stream(std::istream& in) {
	const std::string sql   = read_all(in);
	const auto        spans = split_statements(sql);

	std::vector<std::string> validated;
	validated.reserve(spans.size());

	for (const auto& span : spans) {
		try {
			validated.push_back("[" + std::to_string(span.start_line) + "] " +
			                    validate_statement(span.stmt));
		} catch (SqlError& err) {
			if (err.line == 0)
				err.line = span.start_line;
			throw;
		}
	}

	return validated;
}

// Parses SQL statements from a file path into a list of normalized statement strings.
// Input: filesystem path to a readable file; Output: vector of statements as above.
// Throws std::runtime_error on I/O errors or invalid/unsupported syntax.
std::vector<std::string> parse_sql_file(const std::string& path) {
	std::ifstream file(path);
	if (!file.is_open())
		throw SqlError(SQL_ERROR_IO, 0, "Failed to open SQL file: " + path);

	return parse_sql_stream(file);
}

// Parses SQL statements from standard input into a list of normalized statement strings.
// Input: reads from std::cin until EOF; Output: vector of statements as above.
// Throws std::runtime_error on invalid/unsupported syntax.
std::vector<std::string> parse_sql_stdin() {
	return parse_sql_stream(std::cin);
}

/* Command parsing: tokenize then parse; returns structured command or throws SqlError. */

ParsedCommand parse_statement(const std::string& stmt, int line) {
	std::vector<Token> tokens;
	try {
		tokens = tokenize(stmt);
	} catch (const std::runtime_error& e) {
		throw SqlError(SQL_ERROR_SYNTAX, line, e.what());
	}

	std::size_t   pos = 0;
	ParsedCommand cmd = parse_tokens(tokens, pos, line);

	if (pos != tokens.size())
		throw SqlError(SQL_ERROR_SYNTAX, line, "Unexpected tokens after command.");

	cmd.tokens = tokens;
	return cmd;
}

std::vector<ParsedCommand> parse_sql_stream_commands(std::istream& in) {
	return parse_sql_stream_commands_impl(in);
}

std::vector<ParsedCommand> parse_sql_file_commands(const std::string& path) {
	std::ifstream file(path);
	if (!file.is_open())
		throw SqlError(SQL_ERROR_IO, 0, "Failed to open SQL file: " + path);
	return parse_sql_stream_commands_impl(file);
}

std::vector<ParsedCommand> parse_sql_stdin_commands() {
	return parse_sql_line_commands_impl(std::cin);
}

/* SqlCommand API: tokenize → parse_tokens_cmd → SqlCommand. */

SqlCommand parse_command(const std::string& stmt, int line) {
	std::vector<Token> tokens;
	try {
		tokens = tokenize(stmt);
	} catch (const std::runtime_error& e) {
		throw SqlError(SQL_ERROR_SYNTAX, line, e.what());
	}

	std::size_t pos = 0;
	SqlCommand  cmd = parse_tokens_cmd(tokens, pos, line);

	if (pos != tokens.size())
		throw SqlError(SQL_ERROR_SYNTAX, line, "Unexpected tokens after command.");

	cmd.tokens = std::move(tokens);
	return cmd;
}

static std::vector<SqlCommand> parse_commands_impl(std::istream& in) {
	const std::string sql   = read_all(in);
	const auto        spans = split_statements(sql);

	std::vector<SqlCommand> commands;
	commands.reserve(spans.size());

	for (const auto& span : spans) {
		std::string stmt = trim(span.stmt);
		if (stmt.empty() || stmt.back() != ';')
			continue;
		if (!starts_with_icase(stmt, "CREATE") && !starts_with_icase(stmt, "INSERT") &&
		    !starts_with_icase(stmt, "SELECT"))
			throw SqlError(SQL_ERROR_UNSUPPORTED, span.start_line, "Unsupported command for MVP.");

		commands.push_back(::parse_command(span.stmt, span.start_line));
	}

	return commands;
}

std::vector<SqlCommand> parse_commands(std::istream& in) {
	return parse_commands_impl(in);
}

std::vector<SqlCommand> parse_commands_file(const std::string& path) {
	std::ifstream file(path);
	if (!file.is_open())
		throw SqlError(SQL_ERROR_IO, 0, "Failed to open SQL file: " + path);
	return parse_commands_impl(file);
}

std::vector<SqlCommand> parse_commands_stdin() {
	return parse_commands_impl(std::cin);
}
