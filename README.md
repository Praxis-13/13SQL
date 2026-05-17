# 13SQL – Self-Contained, Serverless SQL Database Engine

## 1. Overview

**13SQL** provides both:

- a **static library** (`lib13sql.a`) containing the database engine components
- a **CLI executable** (`bin/13sql`) for development/testing (reads SQL from stdin or a file)

Unlike client-server databases, 13SQL is designed to be **embedded/serverless**: it can integrate directly into applications, storing data in a **single cross-platform file** while providing full ACID compliance.

It is widely used in applications ranging from embedded systems to mobile devices, desktop apps, and even browsers.

---

## 2. Key Features

* **Serverless Architecture** – No separate server process; the library reads/writes directly to disk files.
* **Self-Contained** – Minimal dependencies; single binary/library.
* **Transactional (ACID)** – Full support for atomic commits, rollback, and crash recovery.
* **Zero Configuration** – No setup, no administration required.
* **Cross-Platform** – Works consistently across all major operating systems.
* **Compact and Efficient** – Minimal memory footprint and high performance for embedded use cases.
* **Full SQL Support** – Including joins, triggers, views, subqueries, and complex queries.

---

## Build (current)

- `make`: build the main executable `bin/13sql`
- `make lib`: build the static library `lib13sql.a`
- `make parser`: build the parser test executable `bin/simple_parser`

## 3. Architecture Overview

13SQL’s internal architecture is modular and consists of the following primary components:

### 3.1 Storage Engine

* Responsible for reading/writing **pages** to the database file.
* Implements **page allocation, caching, and free page management**.
* Only component allowed to access the physical file.

### 3.2 Write-Ahead Logging (WAL)

* Ensures **durability** by logging modifications before committing them to the database file.
* Enables **crash recovery** by replaying committed changes.
* Supports concurrent reads during writes.

### 3.3 Checkpointing

* Flushes **dirty pages** from memory to disk.
* Truncates WAL entries corresponding to persisted pages.
* Maintains database consistency and prevents WAL growth.

### 3.4 Indexing (B+ Trees)

* Organizes table and index pages for **efficient lookups and range queries**.
* Supports balanced tree operations: search, insert, delete, and page splits/merges.

### 3.5 Transaction Management

* Implements **ACID guarantees**:

  * **Atomicity:** Transactions are all-or-nothing.
  * **Consistency:** Database remains valid after transactions.
  * **Isolation:** Concurrent transactions do not interfere.
  * **Durability:** Committed transactions survive crashes.

### 3.6 SQL Parser, AST, Planner & Optimizer

* Converts SQL queries into **abstract syntax trees (ASTs)**.
* Generates **execution plans** using available indexes and statistics.
* Optimizes join order and access paths for efficiency.

### 3.7 Executor & Catalog/Metadata

* Executes query plans by interacting with the storage engine.
* Catalog stores schema information: tables, columns, indexes, and constraints.
* Handles data modification and retrieval using indexed and heap pages.

---

## 4. Data Model

* **Database File:** Single file containing:

  * User table pages
  * Index pages
  * Catalog / schema metadata
* **Pages:** Fixed-size units containing rows or index nodes.
* **WAL File:** Separate append-only log for transactional durability.
* **Catalog / Metadata:** System tables describing structure and indexes.

---

## 5. Technology & Design Principles

* **Language:** ANSI C (primary implementation)
* **Design:** Minimal, self-contained, portable
* **Page-Based Storage:** Database operations occur at the page level
* **Separation of Concerns:** Each subsystem has a clear responsibility
* **Durability First:** WAL guarantees that no committed data is lost
* **Single-File Storage:** Simplifies deployment, backup, and portability

---

## 6. Research & Learning Resources

* Official SQLite Documentation: [https://sqlite.org/docs.html](https://sqlite.org/docs.html)
* SQLite Internals Overview: [https://sqlite.org/internals.html](https://sqlite.org/internals.html)
* *Database System Concepts* – Silberschatz et al.
* *Designing Data-Intensive Applications* – Martin Kleppmann

---

## 7. Use Cases

* Mobile applications (iOS, Android)
* Embedded systems (IoT devices, appliances)
* Desktop applications (Electron, VSCode extensions)
* Web browsers and offline-first applications
* Unit-testing and lightweight storage for small-to-medium datasets

---

## 8. Contribution Guidelines

13SQL is primarily maintained by its original authors, but for educational or research purposes:

* Study the architecture and modular components
* Use the **docs/** and **diagrams/** directories for internal team research
* Follow **page-based and transaction-safe design** principles
* Propose changes with clear reasoning and diagrammatic explanation

---

## 9. Conclusion

13SQL represents a **robust example of a minimal, high-integrity SQL database engine**.
Its simplicity, portability, and ACID compliance make it an ideal subject for **systems-level study, embedded use, and research on database internals**.

src/parser/ast.h
src/parser/ast_node.h
src/planner/query_planner.cpp
src/planner/query_planner.h
src/include/planner/...
src/include/executor/...
src/backend/executor/...
src/storage_engine/row_storage_format.hpp
