#include <cstdint>
#include <gtest/gtest.h>
#include "types/type_id.h"
#include "types/value.h"

TEST(ValueTest,IntegerConstruction){
    minibus::Value value(int32_t{42});

    EXPECT_EQ(value.GetType(), minibus::TypeId::INTEGER);
    EXPECT_FALSE(value.IsNull());
    EXPECT_EQ(value.GetAs<int32_t>(),42);
    EXPECT_EQ(value.ToString(), "42");
}

TEST(ValueTest, FormatsAllSupportedTypesAndNull) {
    EXPECT_EQ(minibus::Value(true).ToString(), "TRUE");
    EXPECT_EQ(minibus::Value(false).ToString(), "FALSE");
    EXPECT_EQ(minibus::Value(int32_t{-17}).ToString(), "-17");
    EXPECT_EQ(minibus::Value(int64_t{9000000000LL}).ToString(), "9000000000");
    EXPECT_EQ(minibus::Value(std::string("Alice")).ToString(), "Alice");
    EXPECT_EQ(minibus::Value::Null(minibus::TypeId::INTEGER).ToString(), "NULL");
    EXPECT_EQ(minibus::Value::Null(minibus::TypeId::VARCHAR).ToString(), "NULL");
}
