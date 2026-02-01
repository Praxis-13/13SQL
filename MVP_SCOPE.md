# MVP Command Scope

## Overview:
- The MVP supports a minimal set of commands to demonstrate full system flow: input → parse → execute → store → retrieve. Anything else is Phase 2+.
- Commands can be entered one per line, or multiple commands separated by semicolons (;) or newlines. Extra whitespace is ignored.

## Supported Commands

#### CREATE TABLE

    CREATE TABLE <table_name>;

-   Creates a table with a fixed internal row format
-   No columns, types, or constraints
-   Table names must be unique

#### INSERT

    INSERT INTO <table_name> VALUES (...);

-   Inserts one row into a table
-   Must match the internal row format
-   Target table must exist

#### SELECT

    SELECT * FROM <table_name>;

-   Returns all rows from a table in insertion order
-   Only SELECT * supported, no filters, joins, or aggregation

## Global Rules

- Commands are case-insensitive
- Whitespace and empty lines are ignored
- Multiple commands can be given in a single line, separated by ;
- Invalid commands return errors but do not crash the program

## Out of Scope (Phase 2+)
- Column definitions, types, schema changes
- UPDATE, DELETE, WHERE, ORDER BY, LIMIT, JOIN
- Transactions, concurrency, multi-table queries
- Complex row formats or compression
