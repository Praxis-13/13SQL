#include "executor/query_renderer.hpp"
#include "storage_engine/row_storage.hpp"

#include <cassert>
#include <iostream>
#include <vector>

// دالة مساعدة باش نكادوا بها فضاء ميموري للـ VARCHAR حيت كيحتاج heap memory
VarChar createMockVarChar(const std::string& str) {
	char* data = new char[str.length()];
	for (size_t i = 0; i < str.length(); ++i) {
		data[i] = str[i];
	}
	return VarChar(data, static_cast<uint16_t>(str.length()));
}

// دالة باش ننظفو الميموري ديال الـ VARCHAR مورا التيست
void freeMockVarChar(VarChar& v) {
	delete[] v.str;
	v.str = nullptr;
}

void test_empty_result() {
	std::cout << "\n--- Test 1: Empty Result Set ---\n";
	executar::QueryResult empty_result;
	QueryRenderer::render(empty_result);
}

void test_wildcard_and_multi_row() {
	std::cout << "\n--- Test 2: Wildcard (SELECT *) & Multi-Row Rendering ---\n";
	executar::QueryResult result;
	result.column_names = {"id", "name", "balance", "is_active"};

	VarChar                  v1   = createMockVarChar("mouad");
	std::vector<ColumnValue> row1 = {
	    ColumnValue(1),     // INT32
	    ColumnValue(v1),    // VARCHAR
	    ColumnValue(19.99), // FLOAT64
	    ColumnValue(true)   // BOOL
	};

	VarChar                  v2   = createMockVarChar("omer");
	std::vector<ColumnValue> row2 = {
	    ColumnValue(2),     // INT32
	    ColumnValue(v2),    // VARCHAR
	    ColumnValue(99.50), // FLOAT64
	    ColumnValue(false)  // BOOL
	};

	result.rows.push_back(row1);
	result.rows.push_back(row2);

	QueryRenderer::render(result);
}


int main() {
	std::cout << "=== RUNNING OUTPUT PROJECTION LAYER TESTS ===\n";

	test_empty_result();
	test_wildcard_and_multi_row();

	std::cout << "\n=== ALL TESTS COMPLETED ===\n";
	return 0;
}
