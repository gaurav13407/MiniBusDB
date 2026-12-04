#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>
#include <string>
#include "types/column.h"
#include "types/schema.h"
#include "types/tuple.h"
#include "types/value.h"

namespace minibus {

TEST(TupleTest, StoresValuesMatchingSchema) {
    Schema schema({
        Column("id", TypeId::INTEGER),
        Column("name", TypeId::VARCHAR)
    });

    Tuple tuple(schema, {
        Value(1),
        Value(std::string("Alice"))
    });

    EXPECT_EQ(tuple.GetValueCount(), 2);
    EXPECT_EQ(tuple.GetValue(0).GetType(), TypeId::INTEGER);
    EXPECT_EQ(tuple.GetValue(1).GetType(), TypeId::VARCHAR);
}

TEST(TupleTest, ThrowsWhenValueCountDoesNotMatchSchema) {
    Schema schema({
        Column("id", TypeId::INTEGER),
        Column("name", TypeId::VARCHAR)
    });

    EXPECT_THROW(
        Tuple(schema, {Value(1)}),
        std::invalid_argument
    );
}

TEST(TupleTest, ThrowsWhenValueTypeDoesNotMatchSchema) {
    Schema schema({
        Column("id", TypeId::INTEGER)
    });

    EXPECT_THROW(
        Tuple(schema, {Value("not an integer")}),
        std::invalid_argument
    );
}

TEST(TupleTest, AllowsNullValue) {
    Schema schema({
        Column("id", TypeId::INTEGER)
    });

    Tuple tuple(schema, {Value::Null(TypeId::INTEGER)});

    EXPECT_TRUE(tuple.GetValue(0).IsNull());
}

TEST(TupleTest, ThrowsWhenValueIndexIsOutOfRange) {
    Schema schema({
        Column("id", TypeId::INTEGER)
    });

    Tuple tuple(schema, {Value(1)});

    EXPECT_THROW(tuple.GetValue(1), std::out_of_range);
}

} // namespace minibus
