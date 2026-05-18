/*
 * sql_defs.h — Authoritative SQL type definitions for 13SQL.
 *
 * Merges grammar (statement kinds) and syntax (operators, conflict actions)
 * into one header so every component has a single include.
 *
 * All SQL keyword strings live in sql_keywords.h.
 */

#ifndef SQL_DEFS_H
#define SQL_DEFS_H

/* ---------------------------------------------------------------------------
 * Statement kinds
 * ---------------------------------------------------------------------------
 * `SqlStatementKind` discriminates the top-level command inside an SqlCommand.
 * MVP entries must remain stable. Future entries are placeholders only —
 * their parse/plan/execute paths are not yet implemented.
 * -------------------------------------------------------------------------*/
typedef enum SqlStatementKind {
	/* ---- MVP (fully supported) ---- */
	SQL_CREATE_TABLE = 0,
	SQL_SELECT,
	SQL_INSERT,

	/* ---- Data manipulation (future) ---- */
	SQL_UPDATE,
	SQL_DELETE,
	SQL_MERGE,

	/* ---- Data definition (future) ---- */
	SQL_DROP_TABLE,
	SQL_ALTER_TABLE,
	SQL_CREATE_INDEX,
	SQL_DROP_INDEX,
	SQL_CREATE_VIEW,
	SQL_DROP_VIEW,
	SQL_CREATE_SCHEMA,
	SQL_DROP_SCHEMA,

	/* ---- Transaction control (future) ---- */
	SQL_BEGIN,
	SQL_COMMIT,
	SQL_ROLLBACK,
	SQL_SAVEPOINT,
	SQL_RELEASE_SAVEPOINT,

	/* ---- Utility / administrative (future) ---- */
	SQL_EXPLAIN,
	SQL_ANALYZE,
	SQL_VACUUM,
	SQL_SHOW,

	SQL_INVALID /* Sentinel — unknown / error */
} SqlStatementKind;

/* ---------------------------------------------------------------------------
 * Binary operators
 * -------------------------------------------------------------------------*/
typedef enum SqlBinaryOp {
	OP_EQ,      /* =   equality */
	OP_NE,      /* !=  or <>  inequality */
	OP_LT,      /* <   less than */
	OP_LE,      /* <=  less or equal */
	OP_GT,      /* >   greater than */
	OP_GE,      /* >=  greater or equal */
	OP_PLUS,    /* +   addition */
	OP_MINUS,   /* -   subtraction */
	OP_STAR,    /* *   multiplication */
	OP_SLASH,   /* /   division */
	OP_PERCENT, /* %   modulo */
	OP_AND,     /* AND logical and */
	OP_OR,      /* OR  logical or */
	OP_LIKE,    /* LIKE pattern match */
	OP_IN,      /* IN  set membership */
	OP_INVALID  /* sentinel */
} SqlBinaryOp;

/* ---------------------------------------------------------------------------
 * Unary operators oprations li kaykhdmo 3la lhaja nfsha bhal price + 100
 * -------------------------------------------------------------------------*/
typedef enum SqlUnaryOp {
	UNARY_PLUS,   /* +   unary plus */
	UNARY_MINUS,  /* -   unary minus / negation */
	UNARY_NOT,    /* NOT logical negation */
	UNARY_INVALID /* sentinel */
} SqlUnaryOp;

/* ---------------------------------------------------------------------------
 * Conflict / upsert actions (INSERT ON CONFLICT …)
 * -------------------------------------------------------------------------*/
typedef enum SqlConflictAction {
	CONFLICT_ROLLBACK, /* rollback transaction on conflict */
	CONFLICT_ABORT,    /* abort statement on conflict */
	CONFLICT_REPLACE,  /* replace existing row on conflict */
	CONFLICT_FAIL,     /* fail statement on conflict */
	CONFLICT_IGNORE,   /* ignore row on conflict */
	CONFLICT_INVALID   /* sentinel */
} SqlConflictAction;

/* ---------------------------------------------------------------------------
 * Sort direction (ORDER BY)
 * -------------------------------------------------------------------------*/
typedef enum SqlSortOrder {
	SORT_ASC,    /* ascending (default) */
	SORT_DESC,   /* descending */
} SqlSortOrder;

/* ---------------------------------------------------------------------------
 * Join types (future)
 * -------------------------------------------------------------------------*/
typedef enum SqlJoinType {
	JOIN_INNER,
	JOIN_LEFT,
	JOIN_RIGHT,
	JOIN_FULL,
	JOIN_CROSS,
	JOIN_INVALID /* sentinel */
} SqlJoinType;

#endif /* SQL_DEFS_H */
