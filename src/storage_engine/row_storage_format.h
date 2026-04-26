#ifndef ROW_STORAGE_FORMAT_H
#define ROW_STORAGE_FORMAT_H

#include <cstdint>
#include <cstring>
#include <iostream>
#include <iterator>

#define PAGE_SIZE 0x1000   // Fixed page size (4KB)
#define OFFSET_MASK 0x7FFF // Lower 15 bits = offset
#define FLAG_MASK 0x8000   // MSB = validity flag

/*
===============================================================================
                                PAGE LAYOUT
===============================================================================

A page is a fixed-size memory region (PAGE_SIZE) organized as follows:

    +---------------------------+
    |        PageHeader         |
    +---------------------------+
    |        Slot array         |  <-- grows forward (low → high addr)
    |   Slot0, Slot1, ...       |
    |   ...                     |
    +---------------------------+
    |        Free space         |
    +---------------------------+
    |        Row data           |  <-- grows backward (high → low addr)
    |   ROWn, ROWn-1, ...       |
    +---------------------------+

Invariants:
- slots grow upward, rows grow downward
- free space is between slot_end_offset and data_free_start_offset
- slot[i] describes a row stored in the data region

===============================================================================
*/

/*
 * Slot: metadata entry describing a row inside the page.
 *
 * Layout (16 bits packed):
 *   offsetAndFlag:
 *     - bits [0..14] : offset (relative to page base)
 *     - bit  [15]    : validity flag (1 = valid, 0 = deleted)
 *
 *   size:
 *     - size of the row in bytes
 *
 * Notes:
 * - offset points into the row region (growing backward)
 */
struct Slot {
	uint16_t offsetAndFlag;
	uint16_t size;
};

/*
 * PageHeader: fixed metadata at the beginning of the page.
 *
 * Fields:
 * - magic:            identifier for page validation
 * - header_version:   format version
 * - flags:            page-level flags (implementation-defined)
 * - page_id:          unique page identifier
 * - table_id:         owning table identifier
 * - slot_end_offset:  end of slot array (first free byte after slots)
 * - data_free_start_offset:
 *                     beginning of free space from the data side
 *
 * Invariants:
 * - slot_end_offset <= data_free_start_offset
 * - free space = [slot_end_offset, data_free_start_offset)
 */

struct PageHeader {
	uint32_t magic;
	uint16_t header_version;
	uint16_t flags;
	uint64_t page_id;
	uint64_t table_id;
	uint16_t slot_end_offset;
	uint16_t data_free_start_offset;
};

/*
 * Row: non-owning view of a row stored inside the page.
 *
 * - row_ptr: pointer to the row data within the page buffer
 * - row_size: size of the row in bytes
 *
 * Note:
 * - This does not copy data.
 * - Pointer becomes invalid if the page is modified or freed.
 */

struct Row {
	unsigned char* row_ptr;
	unsigned int   row_size;
};

/*
 * Page: abstraction over a raw memory page.
 *
 * This class operates directly on a memory buffer (pagePtr) and interprets it
 * according to the layout defined above. No ownership of memory is assumed.
 *
 * Responsibilities:
 * - manage slot directory
 * - manage row insertion/deletion/update
 * - provide iteration over  rows
 *
 * Constraints:
 * - caller must ensure pagePtr points to a valid PAGE_SIZE buffer
 * - no bounds checking beyond basic validation helpers
 * - not thread-safe
 */

class Page {
  private:
	unsigned char* pagePtr; // base address of the page
	PageHeader*    header;  // pointer into pagePtr
	Slot*          slots;   // pointer to slot array

  public:
	/*
	 * Iterator: forward iterator over valid rows in the page.
	 *
	 * Behavior:
	 * - skips invalid (deleted) slots
	 * - dereferences to current row (pointer + size context)
	 * - linear scan over slot array
	 *
	 * Note:
	 * - invalidation occurs if page is modified during iteration
	 */
	struct Iterator {
		Page*          parent;
		unsigned int   row_size;
		unsigned char* row_ptr;
		unsigned int   current_index = 0;
		Iterator(Page* parent);
		Iterator operator*();  // dereference current row
		void     operator++(); // advance to next valid slot

		bool operator!=(const Iterator& other) const;
	};
	/*
	 * Construct page view over raw memory.
	 *
	 * pagePtr must point to a PAGE_SIZE-aligned buffer.
	 */
	Page(unsigned char* pagePtr, PageHeader header);
	/*
	 * Initialize or overwrite the page header.
	 */
	void setPageHeader(PageHeader iheader);
	/*
	 * Extract offset from slot (masked).
	 */
	unsigned int getSlotOffset(Slot& slot);
	/*
	 * Check if slot is marked valid.
	 */
	bool isSlotValid(Slot& slot);
	/*
	 * Set both offset and validity flag in slot.
	 */
	void setSlotOffsetAndFlag(Slot& slot, uint16_t offset, bool valid);
	/*
	 * Update only the validity flag.
	 */
	void setSlotFlag(Slot& slot, bool valid);
	/*
	 * Check if index is within slot array bounds.
	 */
	bool isValidIndex(unsigned int index);
	/*
	 * Access underlying page header.
	 */
	PageHeader& getPageHeader();
	/*
	 * Insert a new row.
	 *
	 * Behavior:
	 * - allocates space from data region (backward growth)
	 * - appends slot entry
	 * - updates header offsets
	 *
	 * Undefined behavior if insufficient space.
	 */
	void insertRow(unsigned char* rowPtr, unsigned long size);
	/*
	 * Mark row as deleted, invalid (lazy deletion).
	 */
	void deleteRow(unsigned int index);
	/*
	 *  overwrite the row if the size is valid
	 */
	void updateRow(unsigned char* rowPtr, unsigned long size, unsigned int index);
	/*
	 *  return a row and it size, throw error if invalid index
	 */
	Row readRow(unsigned int index);

	/*
	 * Iteration API over valid rows.
	 */
	Iterator begin();
	Iterator end();
};

#endif
