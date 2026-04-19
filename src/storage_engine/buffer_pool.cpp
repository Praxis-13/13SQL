#include "buffer_pool.hpp"

// Build a BufferPool with a maximum number of pages.
// Throw error if capacity is 0 or negative.
BufferPool::BufferPool(int cap) : capacity(cap) {
	if (cap <= 0)
		throw std::invalid_argument("capacity must be positive");
}

// Return a pointer to the page with this pageId.
// If page is already in cache, update its last-used time and return it.
// If the page is not in cache, load it from disk using the pager
// and store it in the buffer. If the buffer is full, evict one page first.
Page* BufferPool::getPage(int pageId) {
	if (pageId < 0)
		throw std::invalid_argument("pageId must be non-negative");

	auto it = cache.find(pageId);
	if (it != cache.end()) {
		// Page already exists in cache, mark it as recently used.
		it->second.lastUsed = ++currentTick;
		return &it->second;
	}

	// If cache is full, remove one page.
	if ((int)cache.size() >= capacity)
		evictPage();

	// Create a new empty page.
	Page newPage{};
	newPage.pageId   = pageId;
	newPage.dirty    = false;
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

// Mark a page as changed.
// Changed pages must be written back later.
void BufferPool::markDirty(int pageId) {
	if (pageId < 0)
		throw std::invalid_argument("pageId must be non-negative");

	auto it = cache.find(pageId);
	if (it != cache.end())
		it->second.dirty = true;
}

// Write one page to disk if it was changed.
// After writing, dirty becomes false.
void BufferPool::flushPage(int pageId) {
	if (pageId < 0)
		throw std::invalid_argument("pageId must be non-negative");

	auto it = cache.find(pageId);
	if (it == cache.end())
		return;

	if (it->second.dirty) {
		// Later:
		// pager->writePage(it->second);
		it->second.dirty = false;
	}
}

// Write all changed pages in cache to disk.
void BufferPool::flushAll() {
	for (auto& pair : cache) {
		if (pair.second.dirty)
			flushPage(pair.first);
	}
}

// Remove one page from cache using LRU policy.
// LRU = remove the page that was used the longest time ago.
// If the page is dirty, write it first.
void BufferPool::evictPage() {
	if (cache.empty())
		return;

	auto victim = cache.end();

	// Find the least recently used page.
	for (auto it = cache.begin(); it != cache.end(); ++it) {
		if (victim == cache.end() || it->second.lastUsed < victim->second.lastUsed)
			victim = it;
	}

	if (victim == cache.end())
		return;

	// Save page first if it was modified.
	if (victim->second.dirty)
		flushPage(victim->first);

	cache.erase(victim);
}
