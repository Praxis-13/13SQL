#ifndef SCHEMA_H
#define SCHEMA_H

#include <string>
#include <vector>
#include <stdexcept>
#include <cstdint>

namespace catalog {

/**
 * Supported physical data types in the storage engine.
 */
enum class DataType {
    INT32,
    VARCHAR,
    BOOLEAN
};

/**
 * Definition of a single column within a schema.
 */
struct ColumnDef {
    std::string name;
    DataType type;
    uint32_t size;   // Fixed size for INT32/BOOLEAN, max size for VARCHAR
    uint32_t offset; // Pre-calculated byte offset from the start of the row data
    
    ColumnDef(std::string name, DataType type, uint32_t size, uint32_t offset = 0)
        : name(std::move(name)), type(type), size(size), offset(offset) {}
};

/**
 * Represents the physical layout of a row for a specific table.
 * It manages the columns and pre-calculates their offsets for O(1) access by the planner and executor.
 */
class Schema {
private:
    std::vector<ColumnDef> columns_;
    uint32_t tuple_size_;

public:
    /**
     * Constructs a schema from a list of column definitions.
     * Automatically calculates and sets the byte offset for each column.
     */
    Schema(const std::vector<ColumnDef>& columns) : tuple_size_(0) {
        for (const auto& col : columns) {
            ColumnDef defined_col = col;
            defined_col.offset = tuple_size_;
            tuple_size_ += defined_col.size;
            columns_.push_back(defined_col);
        }
    }

    const std::vector<ColumnDef>& GetColumns() const {
        return columns_;
    }

    uint32_t GetColumnCount() const {
        return columns_.size();
    }

    /**
     * Total size of the row in bytes.
     */
    uint32_t GetTupleSize() const {
        return tuple_size_;
    }

    /**
     * Finds a column by name.
     * Throws an exception if the column is not found.
     */
    const ColumnDef& GetColumn(const std::string& col_name) const {
        for (const auto& col : columns_) {
            if (col.name == col_name) {
                return col;
            }
        }
        throw std::runtime_error("Column not found: " + col_name);
    }
};

} // namespace catalog

#endif // SCHEMA_H
