#include <gtest/gtest.h>
#include "types/column.h"

TEST(ColumnTest, IntegerColumnStoresNameAndType) {
    minibus::Column column("id", minibus::TypeId::INTEGER);

    EXPECT_EQ(column.GetName(), "id");
    EXPECT_EQ(column.GetType(), minibus::TypeId::INTEGER);
}

TEST(ColumnTest, VarcharColumnStoresNameAndType) {
    minibus::Column column("name", minibus::TypeId::VARCHAR);

    EXPECT_EQ(column.GetName(), "name");
    EXPECT_EQ(column.GetType(), minibus::TypeId::VARCHAR);
}

TEST(ColumnTest, ColumnsKeepTheirOwnValues) {
    minibus::Column id_column("id", minibus::TypeId::INTEGER);
    minibus::Column name_column("name", minibus::TypeId::VARCHAR);

    EXPECT_EQ(id_column.GetName(), "id");
    EXPECT_EQ(id_column.GetType(), minibus::TypeId::INTEGER);

    EXPECT_EQ(name_column.GetName(), "name");
    EXPECT_EQ(name_column.GetType(), minibus::TypeId::VARCHAR);
}
