#ifndef CATALOG_H
#define CATALOG_H

#include "schema.h"
#include <string>
#include <unordered_map>
#include <memory>
#include <stdexcept>

namespace catalog {

/**
 * Interface for the System Catalog.
 * Responsible for managing table schemas and metadata.
 */
class Catalog {
public:
    virtual ~Catalog() = default;

    /**
     * Retrieves the schema for a given table name.
     * Returns a pointer to the Schema, or throws an exception if the table doesn't exist.
     */
    virtual const Schema* GetTableSchema(const std::string& table_name) const = 0;
};

/**
 * A simple in-memory implementation of the Catalog for testing and initial development.
 */
class InMemoryCatalog : public Catalog {
private:
    std::unordered_map<std::string, std::shared_ptr<Schema>> tables_;

public:
    const Schema* GetTableSchema(const std::string& table_name) const override {
        auto it = tables_.find(table_name);
        if (it != tables_.end()) {
            return it->second.get();
        }
        throw std::runtime_error("Table not found in catalog: " + table_name);
    }

    /**
     * Registers a new table and its schema in the catalog.
     */
    void CreateTable(const std::string& table_name, const std::vector<ColumnDef>& columns) {
        if (tables_.find(table_name) != tables_.end()) {
            throw std::runtime_error("Table already exists: " + table_name);
        }
        tables_[table_name] = std::make_shared<Schema>(columns);
    }
};

} // namespace catalog

#endif // CATALOG_H
