#include "buffer_pool.hpp"

BufferPool::BufferPool(int cap) : capacity(cap)
{
	if (cap <= 0)
		throw std::invalid_argument("capacity must be positive");
}

Page *BufferPool::getPage(int pageId)
{
	if (pageId < 0)
		throw std::invalid_argument("pageId must be non-negative");

	auto it = cache.find(pageId);
	if (it != cache.end())
	{
		it->second.lastUsed = ++currentTick;
		return &it->second;
	}

	if ((int)cache.size() >= capacity)
		evictPage();

	Page newPage{};
	newPage.pageId = pageId;
	newPage.dirty = false;
	newPage.lastUsed = ++currentTick;

	cache[pageId] = newPage;
	return &cache[pageId];

	// Later:
	// Page newPage = pager->readPage(pageId);
	// cache[pageId] = newPage;
	// newPage.lastUsed = ++currentTick;

	// ----------
	// add page id inside struct page??
	//------------

	// fifoOrder.push(pageId);
	// return (&cache[pageId]);
}

void BufferPool::markDirty(int pageId)
{
	if (pageId < 0)
		throw std::invalid_argument("pageId must be non-negative");

	auto it = cache.find(pageId);
	if (it != cache.end())
		it->second.dirty = true;
}

void BufferPool::flushPage(int pageId)
{
	if (pageId < 0)
		throw std::invalid_argument("pageId must be non-negative");

	auto it = cache.find(pageId);
	if (it == cache.end())
		return;

	if (it->second.dirty)
	{
		// Later:
		// pager->writePage(it->second);
		it->second.dirty = false;
	}
}

void BufferPool::flushAll()
{
	for (auto &pair : cache)
	{
		if (pair.second.dirty)
			flushPage(pair.first);
	}
}

void BufferPool::evictPage()
{
	if (cache.empty())
		return;

	auto victim = cache.end();

	for (auto it = cache.begin(); it != cache.end(); ++it)
	{
		if (victim == cache.end() || it->second.lastUsed < victim->second.lastUsed)
			victim = it;
	}

	if (victim == cache.end())
		return;

	if (victim->second.dirty)
		flushPage(victim->first);

	cache.erase(victim);
}
