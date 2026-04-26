/*
 * Main header for 13SQL: include this to get the public API used across the project.
 * Pulls in grammar, syntax, and parser; add storage/executor/wal headers here as they appear.
 */

#ifndef THIRTEEN_SQL_H
#define THIRTEEN_SQL_H

#include "all.hpp"

<<<<<<< HEAD
/* Grammar: statement kinds (MVP vs future). */
#include "../parser/sql_grammar.h"

/* Syntax: expression/operator enums; depends on sql_grammar.h. */
#include "../parser/sql_syntax.h"

/* Parser: stream/file/stdin parsing into a list of MVP statement strings. */
#include "../parser/parser.h"

#include "pager/pager.hpp"

=======
#include "../parser/sql_keywords.h"
#include "../parser/sql_defs.h"
#include "../parser/ast_node.h"
#include "../parser/ast.h"
#include "../parser/ast_parser.h"
#include "../parser/parser.h"
#include "pager/pager.hpp"


>>>>>>> ebc9161 (ive fixed the structure of the project && add the pager source code)
#endif /* THIRTEEN_SQL_H */
