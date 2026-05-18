# Storage Engine Documentation

- Author: Oussama Errami
- Status: Draft
- Last updated: 2026-01-24

This document describes the architecture, metadata, and internal APIs of our storage engine.
It includes:

- Disk & memory page format
- Public and private API definitions
- Page lifecycle and buffer pool logic
- Flow diagrams for key operations

## Storage Engine Definition

    - A storage engine is the component of a database system responsible for managing the persistent storage of data.
    - It handles pages on disk and in memory, manages allocation, retrieval, and eviction, enforces concurrency control at the page level, and ensures durability by integrating with mechanisms like the write-ahead log (WAL).
    - The storage engine provides internal APIs for low-level page management and public  APIs for higher-level database components (such as the executor or transaction manager) to safely read, modify, and release pages.


## Terminology

- **Page**: smallest unit of storage in the engine
- **Disk Page**: page layout on disk
- **Memory Page**: page layout in RAM
- **Pin Count**: counter for threads using a page
- **Dirty Page**: memory version differs from disk version
- **LRU / CLOCK**: eviction tracking mechanisms
- **WAL**: write-ahead log for durability
- **Cold Page**: a page not recently used, eligible for eviction

## Page Disk Format

### Base Header

| Field     | Size | Description |
|-----------|------|-------------|
| magic     | 4 B  | Page identifier signature |
| size      | 4 B  | Page size |
| version   | 1 B  | Page format version |
| type      | 1 B  | Page type (META, INDEX, HEAP, etc.) |
| flags     | 2 B  | Page flags |
| id        | 8 B  | Unique page ID |
| LSN       | 8 B  | Last log sequence number |
| checksum  | 8 B  | Integrity check |

## Page Memory Format

### Header

| Field          | Description |
|----------------|-------------|
| id             | Page ID (matches disk) |
| payload        | Pointer to page data in memory |
| pin_count      | Number of threads using page |
| flags          | is_dirty, page_io_in_progress, page_read_pending |
| latch          | Mutex / latch for concurrency control |
| LRU            | Clock/ref bit + prev/next pointers for eviction |

## Storage Engine APIs

### Public APIs

- `get_page(page_id)` — fetch page from buffer or disk
- `mark_dirty(page)` — mark page as dirty
- `flush_page(page)` — write dirty page to disk
- `release_page(page)` — release page from use

### Internal / Private APIs

- `allocate_page()` — reserve a free memory slot for a page
- `free_page(page_id)` — mark page as free / reusable

![Storage Engine Diagram](images/storage_engine_general_structe.drawio.png)

## Page Lifecycle

### Get Page

1. Check buffer pool for page
2. If not found, allocate a slot
3. Load page from disk
4. Pin the page
5. Return pointer

![Get page Diagram](images/storage_engine_get_page.drawio.png)

### Flush Page

1. Latch the page
2. Ensure WAL is flushed up to page LSN
3. Write page to disk
4. Mark page as clean
5. Release latch

![Flush page Diagram](images/storage_engine_flush_page.drawio.png)

### Allocate Page

1. Check buffer pool for free slot
2. Evict cold page if pool full
3. Initialize metadata for new slot
4. Return memory slot

![Allocate page Diagram](images/storage_engine_allocate_new_page.drawio.png)

### Free Page

1. Ensure page is unpinned
2. Update allocation metadata (free list / bitmap)
3. Mark memory page invalid

### Release

1. decrement pin count
2. update LRU bit

### Mark Dirty

1. set is_dirty flag
2. update LSN if needed

## Buffer Pool & Eviction

- Pages in memory tracked via LRU / CLOCK
- Pin count prevents eviction of in-use pages
- Eviction policy:
  - Find cold page
  - Flush if dirty
  - Reuse memory slot

## Notes / Future Scaling

- Flags may expand as features grow
- Optional metadata for caching / bloom filters
- Page size alignment with filesystem block for efficiency
- Dirty page batching / background flush strategies
