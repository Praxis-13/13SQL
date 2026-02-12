#ifndef SQL_SYNTAX_H
#define SQL_SYNTAX_H

#include "sql_grammar.h"

/*
 * SQL syntax for 13SQL.
 * Authoritative grammar: docs/sql_syntax.md (MVP and future tiers).
 * This header ties the grammar to the parser: statement kinds and expression/operator enums.
 */

typedef enum SqlBinaryOp
{
    SQL_OP_EQ,      /* =  (equality) */
    SQL_OP_NE,      /* != or <> (inequality) */
    SQL_OP_LT,      /* <  (less than) */
    SQL_OP_LE,      /* <= (less or equal) */
    SQL_OP_GT,      /* >  (greater than) */
    SQL_OP_GE,      /* >= (greater or equal) */
    SQL_OP_PLUS,    /* +  (addition) */
    SQL_OP_MINUS,   /* -  (subtraction) */
    SQL_OP_STAR,    /* *  (multiplication) */
    SQL_OP_SLASH,   /* /  (division) */
    SQL_OP_PERCENT, /* %  (modulo) */
    SQL_OP_AND,     /* AND (logical and) */
    SQL_OP_OR,      /* OR  (logical or) */
    SQL_OP_INVALID  /* sentinel for unknown/error */
} SqlBinaryOp;

typedef enum SqlUnaryOp
{
    SQL_UNARY_PLUS,   /* +  (unary plus) */
    SQL_UNARY_MINUS,  /* -  (unary minus/negation) */
    SQL_UNARY_NOT,    /* NOT (logical negation) */
    SQL_UNARY_INVALID /* sentinel for unknown/error */
} SqlUnaryOp;

typedef enum SqlConflictAction
{
    SQL_CONFLICT_ROLLBACK, /* rollback transaction on conflict */
    SQL_CONFLICT_ABORT,    /* abort statement on conflict */
    SQL_CONFLICT_REPLACE,  /* replace existing row on conflict */
    SQL_CONFLICT_FAIL,     /* fail statement on conflict */
    SQL_CONFLICT_IGNORE,   /* ignore row on conflict */
    SQL_CONFLICT_INVALID   /* sentinel for unknown/error */
} SqlConflictAction;

#endif /* SQL_SYNTAX_H */
