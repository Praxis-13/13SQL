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
    SQL_CREATE_TABLE = 0,
    SQL_SELECT,
    SQL_INSERT,

    /*
     * FUTURE STATEMENTS (NOT REQUIRED FOR MVP)
     *
     * These entries document the broader SQL surface we intend to support
     * later. They should not be assumed to work until their parsing,
     * planning and execution paths are implemented.
     */

    /* Data manipulation */
    SQL_UPDATE,
    SQL_DELETE,
    SQL_MERGE,

    /* Data definition */
    SQL_DROP_TABLE,
    SQL_ALTER_TABLE,
    SQL_CREATE_INDEX,
    SQL_DROP_INDEX,
    SQL_CREATE_VIEW,
    SQL_DROP_VIEW,

    /* Transaction control */
    SQL_BEGIN,
    SQL_COMMIT,
    SQL_ROLLBACK,

    /* Schema / catalog */
    SQL_CREATE_SCHEMA,
    SQL_DROP_SCHEMA,

    /* Utility / administrative */
    SQL_EXPLAIN,
    SQL_ANALYZE,
    SQL_VACUUM,

    SQL_INVALID /* Sentinel for errors / unknown */
} SqlStatementKind;

#endif /* SQL_GRAMMAR_H */
