#ifndef SQL_GRAMMAR_H
#define SQL_GRAMMAR_H

/*
 * SQL grammar overview for 13SQL.
 *
 * This header defines the high-level statement kinds that the parser recognizes.
 * It is intentionally minimal and meant to guide the MVP and future extensions.
 */

typedef enum SqlStatementKind
{
    /*
     * MVP SUPPORTED STATEMENTS
     *
     * These are the statements the first version of the parser and executor
     * will fully support and must remain stable during the MVP.
     */
    SQL_STMT_CREATE_TABLE = 0,
    SQL_STMT_SELECT,
    SQL_STMT_INSERT,

    /*
     * FUTURE STATEMENTS (NOT REQUIRED FOR MVP)
     *
     * These entries document the broader SQL surface we intend to support
     * later. They should not be assumed to work until their parsing,
     * planning and execution paths are implemented.
     */

    /* Data manipulation */
    SQL_STMT_UPDATE,
    SQL_STMT_DELETE,
    SQL_STMT_MERGE,

    /* Data definition */
    SQL_STMT_DROP_TABLE,
    SQL_STMT_ALTER_TABLE,
    SQL_STMT_CREATE_INDEX,
    SQL_STMT_DROP_INDEX,
    SQL_STMT_CREATE_VIEW,
    SQL_STMT_DROP_VIEW,

    /* Transaction control */
    SQL_STMT_BEGIN,
    SQL_STMT_COMMIT,
    SQL_STMT_ROLLBACK,

    /* Schema / catalog */
    SQL_STMT_CREATE_SCHEMA,
    SQL_STMT_DROP_SCHEMA,

    /* Utility / administrative */
    SQL_STMT_EXPLAIN,
    SQL_STMT_ANALYZE,
    SQL_STMT_VACUUM,

    SQL_STMT_INVALID /* Sentinel for errors / unknown */
} SqlStatementKind;

#endif /* SQL_GRAMMAR_H */
