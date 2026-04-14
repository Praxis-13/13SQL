/*
 * Main header for 13SQL: include this to get the public API used across the project.
 * Pulls in grammar, syntax, and parser; add storage/executor/wal headers here as they appear.
 */

#ifndef THIRTEEN_SQL_H
#define THIRTEEN_SQL_H

/* Grammar: statement kinds (MVP vs future). */
#include "parser/sql_grammar.h"

/* Syntax: expression/operator enums; depends on sql_grammar.h. */
#include "parser/sql_syntax.h"

/* AST: command representation (data contract between parser and executor). */
#include "parser/ast.h"

/* Parser: stream/file/stdin parsing into a list of MVP statement strings. */
#include "parser/parser.h"

#endif /* THIRTEEN_SQL_H */
