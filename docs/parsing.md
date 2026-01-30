# 13SQL – SQL Parsing, AST, Planner & Optimizer

## Overview (Why This Exists)

This document explains the **SQL Parsing, AST, Planner & Optimizer** subsystem of **13SQL**.

This subsystem is responsible for taking **raw SQL text** and turning it into a **correct, efficient execution plan** that the executor can run.

Think of this layer as the **brain of the database**:

* Storage knows *how* to read/write data
* WAL knows *how* to recover
* Executor knows *how* to run a plan
* **This subsystem decides *what plan should be run***

---

## My Role on the Project

I am responsible for:

* Designing and implementing SQL parsing
* Defining the AST (Abstract Syntax Tree)
* Validating and rewriting queries
* Planning query execution
* Optimizing queries using indexes and statistics

**Input:** SQL text
**Output:** Execution plan (executor-ready)

---

## High-Level Query Flow

```
SQL Text
   │
   ▼
Lexer (Tokenizer)
   │
   ▼
Parser → AST
   │
   ▼
Semantic Analysis
   │
   ▼
Query Rewrite
   │
   ▼
Logical Plan
   │
   ▼
Optimizer
   │
   ▼
Physical Execution Plan
   │
   ▼
Executor
```

Each stage refines the query from **text → meaning → strategy → mechanics**.

---

## 1. SQL Lexer (Tokenization)

### What It Does

The lexer converts raw SQL text into tokens:

```sql
SELECT name FROM users WHERE age > 30;
```

Becomes:

```
SELECT | IDENT(name) | FROM | IDENT(users) | WHERE | IDENT(age) | > | INT(30)
```

### Key Rules

* Keywords are **case-insensitive** (`select`, `SELECT`)
* Identifiers preserve case (`Users`, `userName`)
* No memory allocation for token text (pointer + length only)

### Why It Matters

The lexer must be:

* Fast
* Deterministic
* Allocation-light

It does **not** know what tables or columns mean — only how text is structured.

---

## 2. Parser & SQL Grammar

### What It Does

The parser converts tokens into an **Abstract Syntax Tree (AST)** using a handwritten **recursive descent parser**.

### Why Recursive Descent

* SQL grammar is large and ambiguous
* Recursive descent is readable and extensible
* Used by SQLite and similar engines

### Example AST

```
SELECT
 ├── columns: name
 ├── from: users
 └── where: age > 30
```

The AST represents **what the query means**, not how it runs.

---

## 3. Expression Parsing (Operator Precedence)

Expressions are parsed using **operator precedence parsing** to handle:

```sql
a + b * c
```

Correctly as:

```
   +
  / \
 a   *
    / \
   b   c
```

This avoids grammar ambiguity and keeps expression parsing compact.

---

## 4. Semantic Analysis & Validation

### What Happens Here

* Table existence checks
* Column existence checks
* Type validation
* Alias resolution
* Aggregate correctness

Example:

```sql
SELECT foo FROM users;
```

→ Error: column `foo` does not exist

This stage gives meaning to identifiers.

---

## 5. Query Rewriting & Normalization

The AST is rewritten into simpler but equivalent forms.

### Examples

* Constant folding
* Predicate simplification
* Predicate pushdown
* View expansion

Before:

```sql
age > 30 AND age > 20
```

After:

```sql
age > 30
```

This improves optimization quality.

---

## 6. Logical Plan Generation

The AST is converted into a **logical plan** using relational operators.

### Common Operators

* TableScan
* IndexScan
* Filter
* Projection
* Join
* Aggregate

### Example

```
Projection(name)
   │
Filter(age > 30)
   │
TableScan(users)
```

This plan is still storage-agnostic.

---

## 7. Planner & Optimizer

### What It Decides

* Table scan vs index scan
* Join order
* Access paths
* Predicate evaluation order

### Inputs

* Logical plan
* Available indexes
* Table statistics

### Example

```sql
SELECT * FROM users WHERE email = 'a@b.com';
```

Optimizer chooses:

```
IndexScan(users.email)
```

Not:

```
FullTableScan(users)
```

---

## 8. Physical Execution Plan (Output)

This is the final output of my subsystem.

### Characteristics

* Fully specified
* Executor-ready
* Deterministic

### Example

```
IndexScan
 ├── table: users
 ├── index: idx_users_email
 └── predicate: email = 'a@b.com'
```

---

## Design Principles

* Correctness before optimization
* Simple, explainable plans
* Clear separation of concerns
* Minimal grammar, extensible design

---

## What This Subsystem Does NOT Do

* Execute queries
* Read/write pages
* Handle WAL or transactions
* Manage memory pages

---

## Why This Matters to the Whole Team

* Bad parsing → invalid queries
* Bad planning → slow queries
* Clean planner → predictable performance
* Clear plans → easier debugging

This subsystem determines **how smart 13SQL feels to users**.

---

## Summary

* SQL text in → execution plan out
* Lexer + Parser build meaning
* Planner + Optimizer choose strategy
* Executor does the work

This layer is the **decision-making core** of 13SQL.
