# Parser pipeline — data shapes for planners

This document describes what goes **into** and **out of** each stage (`tokenizer`, `parser`, `AST builder`) so the query planner can depend on stable contracts. Implementation lives in `tokenizer.h/cpp`, `parser.h/cpp`, `ast_parser.h/cpp`, plus `ast.h`, `ast_node.h`, `sql_defs.h`.

## End-to-end flow

```
Source text (file / stdin / single string)
    → split into semicolon-terminated statements (comments stripped outside strings)
    → tokenize(statement + ";")  → vector<Token>
    → build_ast(tokens, line)     → AstNodePtr (statement root)
    → assembled into SqlCommand   (variant + duplicated token list + optional AST pointer)
```

`parse_command(stmt, line)` runs the full pipeline. `parse_commands` repeats it for every statement in a stream.

---

## 1. Tokenizer

### Input

- **Type:** `std::string` — one SQL statement’s text.
- **Convention:** The parser appends `;` before calling `tokenize()` if the splitter already removed the delimiter; the grammar expects a trailing semicolon in the string passed to `tokenize`.

**Example input string** (as passed to `tokenize` after trimming and `;` append):

```text
SELECT * FROM users;
```

### Output

- **Type:** `std::vector<Token>` where each `Token` is:

| Field   | Meaning |
|--------|---------|
| `type` | `TOKEN_KEYWORD`, `TOKEN_IDENTIFIER`, `TOKEN_LITERAL_INT`, `TOKEN_LITERAL_STRING`, or `TOKEN_SYMBOL` |
| `value`| Keyword text is **uppercased** (e.g. `"SELECT"`). Identifiers and literals keep their parsed form. Symbols are single-character strings like `"*"`, `";"`. |

**Example output** (conceptual; order matches the scanner):

```text
{ KEYWORD,    "SELECT" }
{ SYMBOL,     "*" }
{ KEYWORD,    "FROM" }
{ IDENTIFIER, "users" }
{ SYMBOL,     ";" }
```

**Insert example input:**

```text
INSERT INTO t VALUES (1, 'hi');
```

**Example token sequence:**

```text
{ KEYWORD, "INSERT" }
{ KEYWORD, "INTO" }
{ IDENTIFIER, "t" }
{ KEYWORD, "VALUES" }
{ SYMBOL, "(" }
{ LITERAL_INT, "1" }
{ SYMBOL, "," }
{ LITERAL_STRING, "hi" }
{ SYMBOL, ")" }
{ SYMBOL, ";" }
```

On illegal input, `tokenize` throws `std::runtime_error`; `parse_command` wraps that as `SqlError(SQL_ERROR_SYNTAX, …)`.

---

## 2. AST builder (`build_ast`)

### Input

- `tokens` — `std::vector<Token>` for one statement (same as tokenizer output).
- `line` — 1-based source line (for error messages).

### Output

- **Type:** `AstNodePtr` (`std::unique_ptr<AstNode>`).
- **Root:** Always a **statement** node when non-null: `AstNodeKind` is one of `STMT_*` (MVP: `STMT_SELECT`, `STMT_INSERT`, `STMT_CREATE_TABLE`).
- **Shape:** Tree of nodes; each node has `kind`, `line`, and concrete fields. Children are held as `AstNodePtr` or `AstNodeList`. Downcast with `ast_cast<ConcreteType>(*node)` after checking `kind` (asserts in debug builds).

**Discriminator:** `AstNodeKind` in `ast_node.h` lists statements, expressions (`EXPR_*`), and structural nodes (`NODE_*`). Many kinds are reserved for future grammar; the MVP parser only constructs a subset.

### MVP AST examples (what the planner will see today)

**`SELECT * FROM users;`** — root `AstSelectStmt`:

- `distinct` — `false`
- `select_all` — `true`
- `columns` — one `AstSelectCol` whose `expr` is `AstStar`
- `from` — `AstTableRef` with `name == "users"`, `alias` empty
- `joins`, `where_clause`, `group_by`, `having`, `order_by`, `limit` — empty / `nullptr`

**`INSERT INTO t VALUES (1, 'hi');`** — root `AstInsertStmt`:

- `table_name` — `"t"`
- `columns` — empty (MVP: no explicit column list)
- `values` — two `AstLiteral` nodes: integer `"1"`, string `"hi"`
- `on_conflict` — default `CONFLICT_ABORT`

**`CREATE TABLE t;`** — root `AstCreateTableStmt`:

- `table_name` — `"t"`
- `if_not_exists` — `false`
- `columns` — empty (MVP: no column definitions in the grammar yet)

For unsupported syntax, `build_ast` throws `SqlError` (`SQL_ERROR_SYNTAX` or `SQL_ERROR_UNSUPPORTED`).

---

## 3. `SqlCommand` — primary handoff to planner / executor

After `build_ast`, `parse_command` maps the AST root into `SqlCommand` (`ast.h`):

| Field     | Purpose |
|----------|---------|
| `kind`   | `SqlStatementKind`: `SQL_CREATE_TABLE`, `SQL_SELECT`, `SQL_INSERT` (MVP) |
| `data`   | `std::variant<CreateTableCmd, InsertCmd, SelectCmd>` — compact “AST-lite” snapshot |
| `tokens` | Full `std::vector<Token>` for this statement (same as tokenizer output) |
| `line`   | 1-based statement start line |
| `source` | Statement text after split/trim (no trailing `;` in storage) |
| `ast`    | `AstNodePtr` — same tree as `build_ast`; use this when you need full structure |

### Planner recommendation

- For **future** richer SQL (column lists, `WHERE`, expressions), prefer **`cmd.ast`** and switch on `cmd.ast->kind` / `AstNodeKind`: the variant in `data` is intentionally narrow and **lossy** (e.g. MVP `InsertCmd`/`SelectCmd` only carry what `ast_to_command` copies today).
- For **telemetry / debugging**, `tokens` and `source` mirror the exact input slice.

### MVP `data` variant shapes

- **`CreateTableCmd`** — `table_name: string`
- **`InsertCmd`** — `table_name`, `values: vector<SqlLiteral>` (literals only in MVP mapper)
- **`SelectCmd`** — `table_name`, `select_all: bool`

**Example** — logical contents after parsing `SELECT * FROM users;`:

```text
kind: SQL_SELECT
data: SelectCmd { table_name: "users", select_all: true }
tokens: [ … as in tokenizer section … ]
ast: AstSelectStmt (tree as above)
```

---

## 4. Level-2 API: `ParsedCommand` (`parse_statement`)

For legacy or shallow tooling: `ParsedCommand` holds `type` (`CMD_CREATE_TABLE`, …), optional `table_name` / flat `values` strings, plus the **same** `tokens` vector. It is derived from `SqlCommand`; new planner code should use `parse_command` / `SqlCommand` and `cmd.ast`.

---

## 5. File reference

| File | Role |
|------|------|
| `tokenizer.h/cpp` | `tokenize(string) → vector<Token>` |
| `ast_parser.h/cpp` | `build_ast(tokens, line) → AstNodePtr`; `print_ast` |
| `parser.h/cpp` | Statement splitting; `parse_command`; `SqlCommand` assembly |
| `ast_node.h` | `AstNode`, `AstNodeKind`, concrete statement/expression structs |
| `ast.h` | `SqlCommand`, `SqlLiteral`, command structs, `SqlStatementKind` include |
| `sql_defs.h` | Enums shared by AST and planner (`SqlBinaryOp`, `SqlSortOrder`, …) |

When extending the planner, extend parsing in `ast_parser.cpp`, keep `AstNodeKind` / structs in `ast_node.h` authoritative, and widen `SqlCommand` / `ast_to_command` only if you still want a flattened command view alongside the AST.
