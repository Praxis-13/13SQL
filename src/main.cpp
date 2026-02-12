/*
 * Top-level CLI entry point for 13SQL MVP.
 * Reads SQL from a file path (argv[1]) or stdin and delegates to the simple parser.
 * Returns 0 on success after printing parsed statements, non-zero on clear parse or I/O errors.
 */

#include "13sql.h"

#include <exception>
#include <iostream>

static const char* sql_error_type_string(SqlErrorType type)
{
    switch (type)
    {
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

int main(int argc, char** argv)
{
    /*
     * Entry for the whole project CLI during MVP.
     * Input: optional SQL file path as argv[1], otherwise reads SQL from stdin.
     * Output: prints each accepted MVP SQL statement on its own line or an error message to stderr.
     */
    try
    {
        std::vector<std::string> stmts;

        if (argc > 1)
            stmts = parse_sql_file(argv[1]);

        else
            stmts = parse_sql_stdin();

        for (const auto& s : stmts)

            std::cout << s;

        return 0;
    }
    catch (const SqlError& ex)
    {
        std::cerr << sql_error_type_string(ex.type) << " error";
        if (ex.line > 0)
            std::cerr << " (line " << ex.line << ")";

        std::cerr << ": " << ex.what() << '\n';
        return 1;
    }
    catch (const std::exception& ex)
    {
        std::cerr << "13sql error: " << ex.what() << '\n';
        return 1;
    }
}
