#include "../src/include/executor/filtering.hpp"

#include <cassert>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

static VarChar MakeVarChar(const std::string& text) {
	char* buffer = new char[text.size()];
	std::memcpy(buffer, text.data(), text.size());
	return VarChar(buffer, static_cast<uint16_t>(text.size()));
}

static void ExpectTrue(bool value, const std::string& test_name) {
	if (!value) {
		std::cerr << "FAILED: " << test_name << "\n";
		std::exit(1);
	}
	std::cout << "PASSED: " << test_name << "\n";
}

static void ExpectFalse(bool value, const std::string& test_name) {
	if (value) {
		std::cerr << "FAILED: " << test_name << "\n";
		std::exit(1);
	}
	std::cout << "PASSED: " << test_name << "\n";
}

template <typename Func> static void ExpectThrows(Func fn, const std::string& test_name) {
	try {
		fn();
		std::cerr << "FAILED: " << test_name << " did not throw\n";
		std::exit(1);
	} catch (const std::exception&) {
		std::cout << "PASSED: " << test_name << "\n";
	}
}

int main() {
	std::vector<Column> columns = {
	    Column("id", DATA_TYPE::INT32), Column("name", DATA_TYPE::VARCHAR, 255),
	    Column("age", DATA_TYPE::INT32), Column("active", DATA_TYPE::BOOL),
	    Column("price", DATA_TYPE::FLOAT64)};

	Schema schema("users", columns);

	VarChar name = MakeVarChar("omer");

	std::vector<ColumnValue> row = {ColumnValue(1), ColumnValue(name), ColumnValue(15),
	                                ColumnValue(true), ColumnValue(99.99)};

	ExpectTrue(EvaluateFilter(FilterCondition{"age", ">", int32_t(10)}, row, schema), "age > 10");

	ExpectFalse(EvaluateFilter(FilterCondition{"age", "<", int32_t(10)}, row, schema), "age < 10");

	ExpectTrue(EvaluateFilter(FilterCondition{"id", "=", int32_t(1)}, row, schema), "id = 1");

	ExpectTrue(EvaluateFilter(FilterCondition{"active", "=", true}, row, schema), "active = true");

	ExpectTrue(EvaluateFilter(FilterCondition{"name", "=", std::string("omer")}, row, schema),
	           "name = omer");

	ExpectTrue(EvaluateFilter(FilterCondition{"name", "!=", std::string("ali")}, row, schema),
	           "name != ali");

	ExpectTrue(EvaluateFilter(FilterCondition{"price", ">=", 99.99}, row, schema),
	           "price >= 99.99");

	ExpectThrows(
	    [&]() { EvaluateFilter(FilterCondition{"wrong_column", "=", int32_t(1)}, row, schema); },
	    "unknown column");

	ExpectThrows(
	    [&]() { EvaluateFilter(FilterCondition{"age", "=", std::string("hello")}, row, schema); },
	    "invalid type comparison: age = string");

	ExpectThrows([&]() { EvaluateFilter(FilterCondition{"active", ">", true}, row, schema); },
	             "invalid bool operator: active > true");

	delete[] name.str;

	std::cout << "\nAll filtering tests passed.\n";
	return 0;
}


// if you
// want run this file use this commend :

//     g++ tests /
//     test_filtering.cpp src / backend / executor / filtering.cpp src / storage_engine /
//     row_storage.cpp -
//     I./ src / include - std = c++ 17 - o test_filtering
