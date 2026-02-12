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
    OP_EQ,      /* =  (equality) */
    OP_NE,      /* != or <> (inequality) */
    OP_LT,      /* <  (less than) */
    OP_LE,      /* <= (less or equal) */
    OP_GT,      /* >  (greater than) */
    OP_GE,      /* >= (greater or equal) */
    OP_PLUS,    /* +  (addition) */
    OP_MINUS,   /* -  (subtraction) */
    OP_STAR,    /* *  (multiplication) */
    OP_SLASH,   /* /  (division) */
    OP_PERCENT, /* %  (modulo) */
    OP_AND,     /* AND (logical and) */
    OP_OR,      /* OR  (logical or) */
    OP_INVALID  /* sentinel for unknown/error */
} SqlBinaryOp;

typedef enum SqlUnaryOp
{
    UNARY_PLUS,   /* +  (unary plus) */
    UNARY_MINUS,  /* -  (unary minus/negation) */
    UNARY_NOT,    /* NOT (logical negation) */
    UNARY_INVALID /* sentinel for unknown/error */
} SqlUnaryOp;

typedef enum SqlConflictAction
{
    CONFLICT_ROLLBACK, /* rollback transaction on conflict */
    CONFLICT_ABORT,    /* abort statement on conflict */
    CONFLICT_REPLACE,  /* replace existing row on conflict */
    CONFLICT_FAIL,     /* fail statement on conflict */
    CONFLICT_IGNORE,   /* ignore row on conflict */
    CONFLICT_INVALID   /* sentinel for unknown/error */
} SqlConflictAction;

#endif /* SQL_SYNTAX_H */
