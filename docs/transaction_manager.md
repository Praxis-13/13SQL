# Transaction Manager
    
    - Author: Zakaria Elghmari
    - Status: Draft
    - Last updated: 2026-02-02


    Purpose: To oversee the lifecycle of transactions, ensuring ACID properties are maintained through coordination with the Storage Engine and Write-Ahead Log (WAL).

    Key Responsibility: Intercepting user requests (Begin, Commit, Rollback) and determining if they can safely proceed based on the current system state.

## Architecture & Data Structures (Conceptual)


- The Transaction Control Block (TCB) Every active transaction must be represented by an object containing the following metadata:

    - Transaction ID: A unique, ever-increasing number to identify the specific operation.

    - Current State: A status flag indicating if the transaction is Active, Committing, Aborted, or Finished.

    - Start Timestamp: When the transaction began (useful for debugging or time-based ordering).

    - Held Locks List: A reference to all the data rows this transaction is currently "touching" (so we know what to unlock when it finishes).

    - Last LSN: A pointer to the "Last Log Sequence Number" written to the WAL. This connects the transaction in memory to its history on the disk.

- The Global Manager Context The central brain that manages the system needs to store:

    - Active Transactions List: A registry of all currently running transactions.

    - Global ID Counter: The source of truth for generating the next Transaction ID.

    - References: Links to the Lock Manager (to pause conflicting tasks) and the WAL Manager (to save data).



## State Transition Logic

This defines the lifecycle of a single transaction.

- **State 1**: *ACTIVE*

        Trigger: User sends "BEGIN".

        Behavior: The system allocates a new ID. The transaction is now allowed to request locks and read/write data.

- **State 2**: *COMMITTING*

        Trigger: User sends "COMMIT".

        Behavior: The system stops accepting new writes for this ID. It forces the WAL to save to the physical disk.

- **State 3**: *COMMITTED*

        Trigger: WAL flush is successful.

        Behavior: The data is permanently saved. All locks held by this transaction are released. The ID is removed from the Active List.

- **State 4**: *ABORTED*

        Trigger: User sends "ROLLBACK" OR an error occurs (e.g., deadlock, power failure).

        Behavior: The system reads the log in reverse to undo any changes made to the data pages. Locks are released.

    ![Transaction_state](images/Transaction_state.png)

## Deep Dive: Concurrency Control (Locking)

**This is the "I" in ACID (Isolation). Since you aren't using code, you need to describe the rules your Lock Manager will enforce.**

- A. The Two Types of Locks

    Shared Lock (S-Lock): Used for Reading.

        Rule: Multiple users can hold an S-Lock on the same row at the same time. (Many people can read the same book at once).

    Exclusive Lock (X-Lock): Used for Writing/Modifying.

        Rule: Only ONE user can hold an X-Lock. No one else can read (S-Lock) or write (X-Lock) that row until the X-Lock is released.

- B. The Locking Protocol (Strict Two-Phase Locking) To guarantee isolation, your design should follow this flow:

        Phase 1 (Growing): As the transaction runs, it grabs locks for every row it touches. It never releases a lock during this phase.

        Phase 2 (Shrinking): The transaction releases all its locks at the exact same moment—only when it Commits or Aborts.

        Why? This prevents "Dirty Reads" (where User B reads a value that User A later decides to delete).

- C. Deadlock Detection

        The Problem: Transaction A locks Row 1 and wants Row 2. Transaction B locks Row 2 and wants Row 1. They wait forever.

        The Solution: Your design needs a check (a timeout or a cycle detector). If a transaction waits too long for a lock, the Transaction Manager must kill it (Abort) to break the deadlock.

##  API Interface Definition (Conceptual)

These are the services the Transaction Manager provides to other modules:

    Begin Transaction: Creates a new context and returns an ID.

    Commit Transaction: Validates the state, flushes the Log, releases locks. Returns "Success" or "Failure".

    Rollback Transaction: Reverts changes using the Log, releases locks.

    Get Transaction State: A status check (used by other components to see if a transaction is still alive).