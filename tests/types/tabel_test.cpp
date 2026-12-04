#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "types/column.h"
#include "types/schema.h"
#include "types/table.h"
#include "types/value.h"

namespace minibus {

Schema MakeStudentSchema() {
    return Schema({
        Column("id", TypeId::INTEGER),
        Column("name", TypeId::VARCHAR)
    });
}

TEST(TableTest, StartsWithZeroRows) {
    Table table(MakeStudentSchema());

    EXPECT_EQ(table.GetTupleCount(), 0);
}

TEST(TableTest, InsertsAndRetrievesTuple) {
    Table table(MakeStudentSchema());

    table.InsertTuple({Value(1), Value(std::string("Alice"))});

    ASSERT_EQ(table.GetTupleCount(), 1);
    EXPECT_EQ(table.GetTuple(0).GetValue(0).GetType(), TypeId::INTEGER);
    EXPECT_EQ(table.GetTuple(0).GetValue(1).GetType(), TypeId::VARCHAR);
}

TEST(TableTest, InsertsMultipleTuples) {
    Table table(MakeStudentSchema());

    table.InsertTuple({Value(1), Value(std::string("Alice"))});
    table.InsertTuple({Value(2), Value(std::string("Bob"))});

    ASSERT_EQ(table.GetTupleCount(), 2);
    EXPECT_EQ(table.GetTuple(1).GetValue(0).GetType(), TypeId::INTEGER);
}

TEST(TableTest, RejectsTupleWithWrongValueCount) {
    Table table(MakeStudentSchema());

    EXPECT_THROW(
        table.InsertTuple({Value(1)}),
        std::invalid_argument
    );

    EXPECT_EQ(table.GetTupleCount(), 0);
}

TEST(TableTest, RejectsTupleWithWrongValueType) {
    Table table(MakeStudentSchema());

    EXPECT_THROW(
        table.InsertTuple({
            Value(std::string("not an integer")),
            Value(std::string("Alice"))
        }),
        std::invalid_argument
    );

    EXPECT_EQ(table.GetTupleCount(), 0);
}

TEST(TableTest, ThrowsWhenRetrievingOutOfRangeTuple) {
    Table table(MakeStudentSchema());

    EXPECT_THROW(table.GetTuple(0), std::out_of_range);
}

} // namespace minibus
