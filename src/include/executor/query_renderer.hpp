#ifndef QUERY_RENDERER_HPP
#define QUERY_RENDERER_HPP

#include "executor/executor.hpp"          // get QueryResult
#include "storage_engine/row_storage.hpp" // get ColumnValue and DATA_TYPE

class QueryRenderer {
  public:
    // to render the query result in a human-readable format (e.g., table format)
	static void render(const executar::QueryResult& result);

  private:
	// to convert each cell (ColumnValue) to a string based on its type
	static std::string valueToString(const ColumnValue& col_val);
};

#endif // QUERY_RENDERER_HPP
