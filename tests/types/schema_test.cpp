#include <gtest/gtest.h>
#include <stdexcept>
#include <vector>

#include "types/column.h"
#include "types/schema.h"

TEST(SchemaTest, EmptySchemaHasZeroColumns) {
    minibus::Schema schema(std::vector<minibus::Column>{});

    EXPECT_EQ(schema.GetColumnCount(), 0);
}

TEST(SchemaTest, StoresColumnCount) {
    std::vector<minibus::Column> columns;
    columns.emplace_back("id", minibus::TypeId::INTEGER);
    columns.emplace_back("name", minibus::TypeId::VARCHAR);
    columns.emplace_back("active", minibus::TypeId::BOOLEAN);

    minibus::Schema schema(std::move(columns));

    EXPECT_EQ(schema.GetColumnCount(), 3);
}

TEST(SchemaTest, PreservesColumnOrder) {
    std::vector<minibus::Column> columns;
    columns.emplace_back("id", minibus::TypeId::INTEGER);
    columns.emplace_back("name", minibus::TypeId::VARCHAR);

    minibus::Schema schema(std::move(columns));

    EXPECT_EQ(schema.GetColumn(0).GetName(), "id");
    EXPECT_EQ(schema.GetColumn(0).GetType(), minibus::TypeId::INTEGER);

    EXPECT_EQ(schema.GetColumn(1).GetName(), "name");
    EXPECT_EQ(schema.GetColumn(1).GetType(), minibus::TypeId::VARCHAR);
}

TEST(SchemaTest, OutOfRangeIndexThrows) {
    std::vector<minibus::Column> columns;
    columns.emplace_back("id", minibus::TypeId::INTEGER);

    minibus::Schema schema(std::move(columns));

    EXPECT_THROW(schema.GetColumn(1), std::out_of_range);
}
