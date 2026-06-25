#ifndef PAGE_OPS_H
#define PAGE_OPS_H

#include "storage_engine/row_storage.hpp"
#include "storage_engine/row_storage_format.hpp"

#include <cstdint>
#include <cstring>
#include <vector>
#include <utility>

constexpr uint32_t PAGE_MAGIC = 0x13514C;

inline uint32_t GetRowSerializedSize(const std::vector<ColumnValue>& values) {
	uint32_t total = 0;
	for (const auto& val : values) {
		if (val.type == DATA_TYPE::VARCHAR) {
			total += val.value.VARCHAR.size + sizeof(uint16_t);
		} else {
			switch (val.type) {
			case DATA_TYPE::INT32:  total += 4; break;
			case DATA_TYPE::FLOAT64: total += 8; break;
			case DATA_TYPE::BOOL:   total += 1; break;
			default: throw std::runtime_error("Unknown type in size calculation");
			}
		}
	}
	return total;
}

inline void FreeValues(std::vector<ColumnValue>& values) {
	for (auto& v : values) {
		if (v.type == DATA_TYPE::VARCHAR && v.value.VARCHAR.str) {
			delete[] v.value.VARCHAR.str;
			v.value.VARCHAR.str = nullptr;
		}
	}
}

inline void InitPageHeader(uint8_t* buffer, uint64_t page_id) {
	std::memset(buffer, 0, PAGE_SIZE);
	PageHeader* hdr = reinterpret_cast<PageHeader*>(buffer);
	hdr->magic                  = PAGE_MAGIC;
	hdr->header_version         = 1;
	hdr->flags                  = 0;
	hdr->page_id                = page_id;
	hdr->table_id               = 0;
	hdr->slot_end_offset        = sizeof(PageHeader);
	hdr->data_free_start_offset = PAGE_SIZE;
}

inline bool IsPageInitialized(const uint8_t* buffer) {
	const PageHeader* hdr = reinterpret_cast<const PageHeader*>(buffer);
	return hdr->magic == PAGE_MAGIC &&
	       hdr->slot_end_offset >= sizeof(PageHeader) &&
	       hdr->data_free_start_offset <= PAGE_SIZE &&
	       hdr->slot_end_offset <= hdr->data_free_start_offset;
}

inline uint32_t GetPageFreeSpace(const uint8_t* buffer) {
	if (!IsPageInitialized(buffer)) {
		return PAGE_SIZE - sizeof(PageHeader);
	}
	const PageHeader* hdr = reinterpret_cast<const PageHeader*>(buffer);
	return hdr->data_free_start_offset - hdr->slot_end_offset;
}

inline void InsertRowIntoPage(uint8_t* buffer, const uint8_t* row_data, uint32_t row_size) {
	PageHeader* hdr       = reinterpret_cast<PageHeader*>(buffer);
	uint32_t    needed    = row_size + sizeof(Slot);
	uint32_t    available = hdr->data_free_start_offset - hdr->slot_end_offset;
	if (available < needed) {
		throw std::runtime_error("Page is full");
	}
	uint16_t data_offset = hdr->data_free_start_offset - static_cast<uint16_t>(row_size);
	Slot*    slot        = reinterpret_cast<Slot*>(buffer + hdr->slot_end_offset);
	slot->offsetAndFlag  = (data_offset & OFFSET_MASK) | FLAG_MASK;
	slot->size           = static_cast<uint16_t>(row_size);
	std::memcpy(buffer + data_offset, row_data, row_size);
	hdr->data_free_start_offset  = data_offset;
	hdr->slot_end_offset        += sizeof(Slot);
}

inline std::vector<std::pair<const uint8_t*, uint32_t>> GetValidRows(const uint8_t* buffer) {
	std::vector<std::pair<const uint8_t*, uint32_t>> rows;
	if (!IsPageInitialized(buffer)) return rows;
	const PageHeader* hdr       = reinterpret_cast<const PageHeader*>(buffer);
	uint32_t          slot_count = (hdr->slot_end_offset - sizeof(PageHeader)) / sizeof(Slot);
	const Slot*       slots      = reinterpret_cast<const Slot*>(buffer + sizeof(PageHeader));
	for (uint32_t i = 0; i < slot_count; ++i) {
		if (slots[i].offsetAndFlag & FLAG_MASK) {
			uint32_t offset = slots[i].offsetAndFlag & OFFSET_MASK;
			rows.emplace_back(buffer + offset, slots[i].size);
		}
	}
	return rows;
}

#endif
