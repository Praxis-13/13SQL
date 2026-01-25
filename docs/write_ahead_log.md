# Introduction – The Problem

When data is stored in a database, write operations are not always safe.
A system crash, power failure, or hardware error can occur while data is being written to disk.

If this happens **in the middle of a write operation**, the database may be left in an **inconsistent or corrupted state**.
This makes it difficult to know which changes were fully applied and which were not.

To handle crashes during data writes, databases use techniques such as:

- **Write-Ahead Logging (WAL)**
- **Journaling**
- **Shadow Paging**


Among these, **WAL is the most widely used solution** because it ensures durability, supports recovery, and offers good performance.

---

# WAL vs Journaling (UNDO / REDO)

| Aspect        | Journaling        | WAL            |
|--------------|------------------|----------------|
| Safety        | ✅ Safe           | ✅ Safe         |
| Recovery      | ⚠️ UNDO + REDO    | ✅ Mostly REDO  |
| Performance   | ⚠️ Medium         | ✅ Better       |
| Modern DB use | ⚠️ Limited        | ✅ Very common  |

---

# WAL vs Shadow Paging

| Aspect           | Shadow Paging | WAL         |
|------------------|---------------|-------------|
| Partial writes   | ✅ Avoided    | ✅ Avoided  |
| Implementation   | ❌ Complex    | ✅ Simple   |
| Disk usage       | ❌ High       | ✅ Efficient|
| Concurrency      | ❌ Limited    | ✅ Good     |
| Real-world use   | ❌ Rare       | ✅ Standard |





# Why Write-Ahead Logging (WAL) Is the Best Solution

## 1️⃣ Prevents Data Corruption
Changes are written to a **log before** updating data files.
This avoids partial writes and keeps the database consistent after crashes.
#### WAL — COMPLETE PROCESS (SIDE BY SIDE VIEW)
```
┌───────────────────────────┐   ┌───────────────────────────┐   ┌───────────────────────────┐   ┌───────────────────────────┐
│        INITIAL STATE      │   │     WRITE TO WAL (LOG)     │   │          COMMIT           │   │     CHECKPOINT / APPLY    │
└───────────────────────────┘   └───────────────────────────┘   └───────────────────────────┘   └───────────────────────────┘

[ DATA FILE ]                    [ DATA FILE ]                    [ DATA FILE ]                    [ DATA FILE ]
+----------------------+          +----------------------+          +----------------------+          +----------------------+
| id=1 balance = 100  |          | id=1 balance = 100  |          | id=1 balance = 100  |          | id=1 balance = 50   |
+----------------------+          +----------------------+          +----------------------+          +----------------------+

[ WAL FILE ]                     [ WAL FILE ]                     [ WAL FILE ]                     [ WAL FILE ]
+----------------------+          +------------------------------+ +------------------------------+ +----------------------+
| (empty)              |          | TX1 START                    | | TX1 START                    | | (can be cleaned)     |
|                      |          | page: accounts.id=1          | | page: accounts.id=1          | |                      |
|                      |          | new balance = 50             | | new balance = 50             | |                      |
|                      |          |                              | | TX1 COMMIT                   | |                      |
+----------------------+          +------------------------------+ +------------------------------+ +----------------------+

```



## 2️⃣ Guarantees Atomicity
A transaction is either **fully applied** or **not applied at all**.
Incomplete transactions can be safely ignored during recovery.

#### CASE 1 — TRANSACTION COMMITTED (APPLIED)
```
┌───────────────────────────────┐
│        TRANSACTION TX1        │
└───────────────────────────────┘

STEP 1: WRITE TO WAL
[ WAL FILE ]
+----------------------------------+
| TX1 START                        |
| change: balance = 50             |
+----------------------------------+

STEP 2: COMMIT
[ WAL FILE ]
+----------------------------------+
| TX1 START                        |
| change: balance = 50             |
| TX1 COMMIT                       |
+----------------------------------+

STEP 3: APPLY TO DATA (or later)
[ DATA FILE ]
+----------------------+
| balance = 50         |
+----------------------+

RESULT:
✔ TX1 IS FULLY APPLIED


```

#### CASE 2 — TRANSACTION NOT COMMITTED (IGNORED)
```
┌───────────────────────────────┐
│        TRANSACTION TX2        │
└───────────────────────────────┘

STEP 1: WRITE TO WAL
[ WAL FILE ]
+----------------------------------+
| TX2 START                        |
| change: balance = 70             |
+----------------------------------+

STEP 2: CRASH 💥 (NO COMMIT)
        X

[ DATA FILE ]
+----------------------+
| balance = 50         |  ← unchanged
+----------------------+

RECOVERY:
READ WAL
→ TX2 HAS NO COMMIT
→ IGNORE TX2

RESULT:
✔ TX2 IS NOT APPLIED AT ALL


```
## 3️⃣ Ensures Durability
Once a transaction is committed, its changes are safely stored in the log.
Committed data will not be lost even if the system crashes.

## 4️⃣ Efficient Crash Recovery
After a crash, the database can be restored by **replaying the log (REDO)**.
Recovery is fast and reliable.

#### 💥 CRASH HANDLING (STILL SIDE BY SIDE)
```
┌───────────────────────────┐   ┌───────────────────────────┐
│ CRASH BEFORE DATA WRITE   │   │ CRASH DURING DATA WRITE   │
└───────────────────────────┘   └───────────────────────────┘

[ DATA FILE ]                    [ DATA FILE ]
+----------------------+          +----------------------+
| balance = 100        |          | balance = 5???       |
+----------------------+          +----------------------+

[ WAL FILE ]                     [ WAL FILE ]
+------------------------------+ +------------------------------+
| TX1 START                    | | TX1 START                    |
| new balance = 50             | | new balance = 50             |
| TX1 COMMIT                   | | TX1 COMMIT                   |
+------------------------------+ +------------------------------+

RECOVERY ACTION                 RECOVERY ACTION
--------------                 --------------
READ WAL                       READ WAL
TX1 COMMITTED                  TX1 COMMITTED
REDO TX1                       REDO TX1

FINAL RESULT                   FINAL RESULT
+----------------------+       +----------------------+
| balance = 50         |       | balance = 50         |
+----------------------+       +----------------------+


```

## 5️⃣ Better Performance
Log writes are **sequential** and faster than random page writes.
Data pages do not need to be flushed on every commit.

## 6️⃣ Supports Concurrency
Readers can continue accessing data while writers append to the WAL.
This improves read/write concurrency in multi-user systems.

    This section describes WAL as a general database technique,
    independent of any specific database implementation.



---
######

                        How WAL Handles Read Operations

## Read Operations with WAL — General Concept

When a database operates in WAL mode, write operations
do not immediately update the main data file.
Instead, changes are appended to a log.

This raises an important question:
How can a reader see a consistent view of the data
while some updates exist only in the WAL?

To solve this, WAL-based systems follow these principles:

⭐ • Readers always read a consistent snapshot of the database

⭐ • Each reader works with a fixed log position (LSN)

⭐ • Changes after that position are invisible to the reader

⭐ • Data may come from:
- the main database file
- or the write-ahead log

⭐ • Readers never see partial or uncommitted changes


        🧠 Timeline view (WAL + snapshot)

                TIME ─────────────────────────────────────────────▶

                WAL (append-only log):
                ┌──────────────────────────────────────────────────┐
                │ F1 │ F2 │ F3 │ F4 │ F5 │ F6 │ F7 │ F8 │ F9 │
                └──────────────────────────────────────────────────┘
                ▲                   ▲
                │                   │
                COMMIT T1           COMMIT T2

                        Reader starts here
                        Snapshot LSN = 6


        👀 What does the reader see?

                Snapshot LSN = 6

                Visible WAL frames:
                F1 F2 F3 F4 F5 F6   ✅

                Invisible WAL frames:
                F7 F8 F9            ❌ (written after snapshot)
        ➡️ The reader behaves as if time stopped at LSN = 6


### 📄 Where does the data come from?
For each page, the reader decides where to read it from.

        🟢 Case 1: Page NOT updated before the snapshot
                Database file:
                Page A (clean, old version)
        ➡️ Reader reads directly from the database file
---
        🔵 Case 2: Page updated in WAL before the snapshot
                Database file:
                Page B (old)

                WAL:
                F4 → Page B (new version)   ← last update ≤ LSN 6

        ➡️ Reader reads Page B from WAL, not from DB


#### 🔒 Why readers never see partial changes
        Example: uncommitted write
                WAL:
                F7 → UPDATE Page C
                (no COMMIT yet)

                Reader snapshot LSN = 6


        ➡️

        F7 > snapshot LSN

        No COMMIT

        ❌ Reader ignores it completely
---
        Even if the data exists in WAL, it is not visible

        🧩 Full picture in one diagram
                                Reader Snapshot (LSN = 6)
                                        │
                                        ▼
                WAL:   [F1][F2][F3][F4][F5][F6] | [F7][F8][F9]
                └───── visible ─────┘   └─ invisible ─┘

                DB:    Pages that were not updated before F6




