#pragma once

#include <queue>
#include <map>
#include <array>

#include <stdexcept>
#include <cstddef>

constexpr std::size_t PAGE_SIZE = 4096;

struct Page
{
	int pageId = -1;
	bool dirty = false;
	std::size_t lastUsed = 0;
	std::array<char, PAGE_SIZE> data{};
};

class BufferPool
{
private:
	int capacity;
	std::map<int, Page> cache;
	std::size_t currentTick = 0;

public:
	explicit BufferPool(int cap);

	Page *getPage(int pageId);
	void markDirty(int pageId);
	void flushPage(int pageId);
	void flushAll();
	void evictPage();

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
