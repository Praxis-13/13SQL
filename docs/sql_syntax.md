# SQL syntax for 13SQL

Concrete SQL forms the parser aims to support. Two tiers:

1. **MVP syntax** – supported in the first version.
2. **Future syntax** – reserved for later.

Whitespace is free-form; keywords are case-insensitive.

---

## MVP syntax

### CREATE TABLE

```
create_table_stmt ::=
    "CREATE" "TABLE" [ "IF" "NOT" "EXISTS" ] table_name "(" column_def_list ")"
    [ table_constraint_list ]
    [ table_options ]
    ";"

column_def_list   ::= column_def { "," column_def }

column_def        ::=
    column_name type_name
    [ "PRIMARY" "KEY" ]
    [ "NOT" "NULL" ]
    [ "UNIQUE" ]
    [ "DEFAULT" literal ]

table_constraint_list ::=
    "," table_constraint { "," table_constraint }

table_constraint  ::=
    "PRIMARY" "KEY" "(" column_name_list ")"
  | "UNIQUE" "(" column_name_list ")"

column_name_list  ::= column_name { "," column_name }

table_options     ::=  /* placeholder for future storage options */
```

### SELECT

```
select_stmt ::=
    "SELECT" [ "DISTINCT" | "ALL" ] select_list
    "FROM" from_item_list
    [ "WHERE" search_condition ]
    [ "GROUP" "BY" group_by_list ]
    [ "HAVING" search_condition ]
    [ "ORDER" "BY" order_by_list ]
    [ "LIMIT" limit_expr [ "OFFSET" offset_expr ] ]
    ";"

select_list       ::= "*" | select_item { "," select_item }
select_item       ::= expression [ "AS" alias ]

from_item_list    ::= from_item { "," from_item }
from_item         ::= table_reference [ table_alias ]

search_condition  ::= expression   /* boolean-valued */

group_by_list     ::= expression { "," expression }
order_by_list     ::= order_by_item { "," order_by_item }
order_by_item     ::= expression [ "ASC" | "DESC" ]

limit_expr        ::= literal | parameter
offset_expr       ::= literal | parameter
```

### INSERT

```
insert_stmt ::=
    "INSERT" [ "OR" conflict_action ] "INTO" table_name
    [ "(" column_name_list ")" ]
    insert_source
    ";"

conflict_action   ::= "ROLLBACK" | "ABORT" | "REPLACE" | "FAIL" | "IGNORE"

insert_source     ::=
    "VALUES" "(" value_list ")"
    { "," "(" value_list ")" }
  | select_stmt   /* INSERT ... SELECT, may be later */

value_list        ::= expression { "," expression }
```

### Expressions (MVP subset)

```
expression        ::=
    literal
  | column_reference
  | parameter
  | "(" expression ")"
  | expression binary_op expression
  | unary_op expression

binary_op         ::=
    "+" | "-" | "*" | "/" | "%"
  | "=" | "!=" | "<>" | "<" | "<=" | ">" | ">="
  | "AND" | "OR"

unary_op          ::= "+" | "-" | "NOT"

literal           ::= numeric_literal | string_literal | "NULL"
parameter         ::= "?" numeric_literal?
```

---

## Future syntax (not required for MVP)

- UPDATE ... SET ...
- DELETE FROM ...
- ALTER TABLE ...
- CREATE INDEX / DROP INDEX
- CREATE VIEW / DROP VIEW
- JOIN variants: INNER, LEFT, RIGHT, FULL, CROSS
- Aggregates: COUNT, SUM, MIN, MAX, AVG with GROUP BY
- Subqueries in SELECT, FROM, WHERE, and EXISTS
- Transaction control: BEGIN, COMMIT, ROLLBACK
- Pragmas / engine-specific: ANALYZE, VACUUM, etc.

Add to the grammar above only when we support them end-to-end (parser → planner → executor).
