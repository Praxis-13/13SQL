#ifndef ROW_STORAGE_FORMAT_H
#define ROW_STORAGE_FORMAT_H
#include <cstring>
#include <iostream>
#include <iterator>
#define PAGE_SIZE 0x1000
#define OFFSET_MASK 0x7FFF
#define FLAG_MASK 0x8000
using uint16_t = unsigned short;
using uint32_t = unsigned int;
using uint64_t = unsigned long;
/*
---------PAGE--------------
        HEADER
        SLOT0
        SLOT1
        SLOT2
        SLOT3
....... slote_end ......    slots grow forward

        FREE SPACE

....... row_end ......      rows grow backward
        ROW3
        ROW2
        ROW1
        ROW0
--------------------------
*/

struct Slot {
	uint16_t offsetAndFlag;
	uint16_t size;
};

struct PageHeader {
	uint32_t magic;
	uint16_t header_version;
	uint16_t flags;
	uint64_t page_id;
	uint64_t table_id;
	uint16_t slot_end_offset;
	uint16_t data_free_start_offset;
};

class Page {
  private:
	unsigned char* pagePtr;
	PageHeader*    header;
	Slot*          slots;

	void putRow(unsigned char* rowPtr, unsigned long size);

  public:
	// metadata
	struct Iterator {
		Page*          parent;
		unsigned int   row_size;
		unsigned char* row_ptr;
		unsigned int   current_index = 0;
		Iterator(Page* parent);
		Iterator operator*();
		void     operator++();
		bool     operator!=(const Iterator& other) const;
	};
	Page(unsigned char* pagePtr, PageHeader header);
	void         setPageHeader(PageHeader iheader);
	unsigned int getSlotOffset(Slot& slot);
	bool         isSlotValid(Slot& slot);
	void         setSlotOffsetAndFlag(Slot& slot, uint16_t offset, bool valid);
	void         setSlotFlag(Slot& slot, bool valid);
	bool         isValidIndex(unsigned int index);

	PageHeader& getPageHeader();
	// insert delete update read
	void           insertRow(unsigned char* rowPtr, unsigned long size);
	void           deleteRow(unsigned int index);
	void           updateRow(unsigned char* rowPtr, unsigned long size, unsigned int index);
	unsigned char* readRow();

	// iteration over rows;
	Iterator begin();
	Iterator end();
};

#endif
