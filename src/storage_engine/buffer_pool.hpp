#pragma once

#include <queue>
#include <map>
#include <array>

#include <stdexcept>
#include <cstddef>

constexpr std::size_t PAGE_SIZE = 4096;

struct Page {
	int                         pageId   = -1;    // Unique id of the page
	bool                        dirty    = false; // True if page was modified
	std::size_t                 lastUsed = 0;     // Used for LRU replacement
	std::array<char, PAGE_SIZE> data{};           // Raw page data
};

class BufferPool {
  private:
	int                 capacity;        // Max number of pages in memory
	std::map<int, Page> cache;           // pageId -> Page
	std::size_t         currentTick = 0; // Counter for tracking recent use

  public:
	explicit BufferPool(int cap); // Create buffer pool with fixed capacity

	Page* getPage(int pageId);   // Get page from cache or create/load it
	void  markDirty(int pageId); // Mark page as modified
	void  flushPage(int pageId); // Write one page back to disk
	void  flushAll();            // Write all dirty pages back
	void  evictPage();           // Remove one page using LRU
};

// class			Pager;
// class BufferPool
// {
//   private:
// 	int capacity;
// 	std::unordered_map<int, Page> cache;
// 	std::queue<int> fifoOrder;
// 	Pager *pager;

//   public:
// 	BufferPool(int cap, Pager *p);

// 	Page *getPage(int pageId);
// 	void markDirty(int pageId);
// 	void flushPage(int pageId);
// 	void flushAll();
// 	void evictPage();
// };
