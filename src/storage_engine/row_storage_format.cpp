#include "row_storage_format.hpp"

#include <stdexcept>
#include <strings.h>

Page::Page(unsigned char* pagePtr, PageHeader header) {
	this->pagePtr = pagePtr;
	this->header  = reinterpret_cast<PageHeader*>(pagePtr);
	this->setPageHeader(header);
	this->slots = reinterpret_cast<Slot*>(pagePtr + this->header->slot_end_offset);
}

void Page::setPageHeader(PageHeader iheader) {
	this->header->magic                  = iheader.magic;
	this->header->header_version         = iheader.header_version;
	this->header->flags                  = iheader.flags;
	this->header->page_id                = iheader.page_id;
	this->header->table_id               = iheader.table_id;
	this->header->slot_end_offset        = sizeof(PageHeader);
	this->header->data_free_start_offset = PAGE_SIZE;
}

PageHeader& Page::getPageHeader() {
	return *(this->header);
}

unsigned int Page::getSlotOffset(Slot& slot) {
	return slot.offsetAndFlag & OFFSET_MASK;
}
bool Page::isSlotValid(Slot& slot) {
	return slot.offsetAndFlag & FLAG_MASK;
}

void Page::setSlotOffsetAndFlag(Slot& slot, uint16_t offset, bool valid) {
	slot.offsetAndFlag = (offset & OFFSET_MASK) | (valid ? FLAG_MASK : 0);
}

void Page::setSlotFlag(Slot& slot, bool valid) {
	slot.offsetAndFlag = (slot.offsetAndFlag & OFFSET_MASK) | (valid ? FLAG_MASK : 0);
}

bool Page::isValidIndex(unsigned int index) {

	return (index * sizeof(Slot)) + sizeof(PageHeader) < this->header->slot_end_offset;
}
void Page::insertRow(unsigned char* rowPtr, unsigned long size) {

	unsigned int spaceNeeded    = size + sizeof(Slot);
	unsigned int spaceAvailabel = header->data_free_start_offset - header->slot_end_offset;
	if (spaceAvailabel < spaceNeeded) {
		throw std::runtime_error("Page is full.");
	}
	Slot* newSlot = reinterpret_cast<Slot*>(this->pagePtr + this->header->slot_end_offset);
	newSlot->size = size;
	this->setSlotOffsetAndFlag(*newSlot, this->header->data_free_start_offset - size, true);
	memcpy(this->pagePtr + this->getSlotOffset(*newSlot), rowPtr, size);
	this->header->data_free_start_offset -= size;
	this->header->slot_end_offset += sizeof(Slot);
}

void Page::updateRow(unsigned char* rowPtr, unsigned long size, unsigned int index) {
	if (!this->isValidIndex(index)) {
		throw std::runtime_error("Out of Range index");
	}
	if (this->slots[index].size < size) {
		throw std::runtime_error("Slot size is small for the new row");
	}
	memcpy(this->pagePtr + this->getSlotOffset(this->slots[index]), rowPtr, size);
	this->setSlotOffsetAndFlag(this->slots[index], getSlotOffset(slots[index]), true);
	this->slots[index].size = size;
}

void Page::deleteRow(unsigned int index) {

	if (!this->isValidIndex(index)) {
		throw std::runtime_error("Out of Range index");
	}
	this->setSlotFlag(this->slots[index], false);
}
Row Page::readRow(unsigned int index) {
	if (!this->isValidIndex(index)) {
		throw std::runtime_error("Out of Range index");
	}
	Row row;
	row.row_ptr  = this->slots[index].offsetAndFlag + this->pagePtr;
	row.row_size = this->slots[index].size;
	return row;
}

Page::Iterator Page::begin() {
	auto it          = Page::Iterator(this);
	it.current_index = 0;
	it.row_ptr       = this->pagePtr + this->getSlotOffset(this->slots[0]);
	it.row_size      = this->slots[0].size;
	return it;
}
Page::Iterator Page::end() {
	auto it          = Page::Iterator(this);
	it.current_index = (this->header->slot_end_offset - sizeof(PageHeader)) / sizeof(Slot);
	return it;
}

Page::Iterator::Iterator(Page* iparent) {
	this->parent        = iparent;
	this->current_index = 0;
	this->row_ptr       = nullptr;
	this->row_size      = 0;
};

Page::Iterator Page::Iterator::operator*() {
	return *this;
}

void Page::Iterator::operator++() {
	this->current_index++;
	if (this->parent->isValidIndex(this->current_index)) {
		this->row_ptr  = (parent->pagePtr + parent->getSlotOffset(parent->slots[current_index]));
		this->row_size = parent->slots[current_index].size;
	}
}

bool Page::Iterator::operator!=(const Iterator& other) const {
	return this->current_index != other.current_index;
}
