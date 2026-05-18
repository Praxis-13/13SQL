// test_buffer_pool.cpp

#include "../src/storage_engine/buffer_pool.hpp"

#include <iostream>
#include <stdexcept>

static int g_passed = 0;
static int g_failed = 0;

void check(bool condition, const std::string& message) {
	if (!condition)
		throw std::runtime_error(message);
}

void run_test(void (*test)(), const std::string& testName) {
	std::cout << "[TEST] " << testName << std::endl;

	try {
		test();
		std::cout << "[PASS] " << testName << "\n" << std::endl;
		++g_passed;
	} catch (const std::exception& e) {
		std::cout << "[FAIL] " << testName << " -> " << e.what() << "\n" << std::endl;
		++g_failed;
	} catch (...) {
		std::cout << "[FAIL] " << testName << " -> unknown error\n" << std::endl;
		++g_failed;
	}
}

void test_constructor_valid() {
	BufferPool pool(2);
	check(true, "constructor should work");
}

void test_constructor_invalid() {
	bool thrown = false;

	try {
		BufferPool pool(0);
	} catch (const std::invalid_argument&) {
		thrown = true;
	}

	check(thrown, "BufferPool(0) should throw");
}

void test_get_new_page() {
	BufferPool pool(2);

	Page* p = pool.getPage(5);

	check(p != nullptr, "page pointer is null");
	check(p->pageId == 5, "pageId should be 5");
	check(p->dirty == false, "new page should not be dirty");
	check(p->lastUsed == 1, "lastUsed should be 1");
}

void test_get_same_page_again() {
	BufferPool pool(2);

	Page* p1 = pool.getPage(1);
	Page* p2 = pool.getPage(1);

	check(p1 == p2, "should return same page from cache");
	check(p2->lastUsed == 2, "lastUsed should update to 2");
}

void test_get_invalid_page_id() {
	BufferPool pool(2);
	bool       thrown = false;

	try {
		pool.getPage(-1);
	} catch (const std::invalid_argument&) {
		thrown = true;
	}

	check(thrown, "getPage(-1) should throw");
}

void test_mark_dirty() {
	BufferPool pool(2);

	Page* p = pool.getPage(1);
	check(p->dirty == false, "page should start clean");

	pool.markDirty(1);
	check(p->dirty == true, "page should become dirty");
}

void test_flush_page() {
	BufferPool pool(2);

	Page* p = pool.getPage(1);
	pool.markDirty(1);
	check(p->dirty == true, "page should be dirty before flush");

	pool.flushPage(1);
	check(p->dirty == false, "page should be clean after flush");
}

void test_flush_all() {
	BufferPool pool(3);

	Page* p1 = pool.getPage(1);
	Page* p2 = pool.getPage(2);
	Page* p3 = pool.getPage(3);

	pool.markDirty(1);
	pool.markDirty(2);
	pool.markDirty(3);

	pool.flushAll();

	check(p1->dirty == false, "page 1 should be clean");
	check(p2->dirty == false, "page 2 should be clean");
	check(p3->dirty == false, "page 3 should be clean");
}

void test_lru_evict() {
	BufferPool pool(2);

	pool.getPage(1); // tick 1
	pool.getPage(2); // tick 2
	pool.getPage(1); // tick 3, page 1 is newest
	pool.getPage(3); // should evict page 2

	Page* p1 = pool.getPage(1);
	check(p1->pageId == 1, "page 1 should still exist");

	Page* p2 = pool.getPage(2);
	check(p2->pageId == 2, "page 2 should be recreated after eviction");
	check(p2->dirty == false, "recreated page 2 should be clean");
}

int main() {
	run_test(test_constructor_valid, "Constructor: valid capacity");
	run_test(test_constructor_invalid, "Constructor: invalid capacity throws");
	run_test(test_get_new_page, "getPage: create new page");
	run_test(test_get_same_page_again, "getPage: return same cached page");
	run_test(test_get_invalid_page_id, "getPage: invalid pageId throws");
	run_test(test_mark_dirty, "markDirty: page becomes dirty");
	run_test(test_flush_page, "flushPage: dirty page becomes clean");
	run_test(test_flush_all, "flushAll: all dirty pages become clean");
	run_test(test_lru_evict, "evictPage: LRU page is removed");

	std::cout << "========================\n";
	std::cout << "Passed: " << g_passed << '\n';
	std::cout << "Failed: " << g_failed << '\n';
	std::cout << "========================\n";

	return (g_failed == 0) ? 0 : 1;
}
