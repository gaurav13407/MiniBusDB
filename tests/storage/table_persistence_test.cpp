#include <gtest/gtest.h>

#include <cstdio>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "storage/table_persistence.h"
#include "types/column.h"
#include "types/schema.h"
#include "types/table.h"
#include "types/value.h"

namespace minibus {
namespace {

constexpr const char* kTestFile = "table_persistence_test.db";

class TablePersistenceTest : public ::testing::Test {
protected:
    void TearDown() override {
        std::remove(kTestFile);
    }

    Schema MakeSchema() {
        return Schema({
            Column("id", TypeId::INTEGER),
            Column("active", TypeId::BOOLEAN),
            Column("score", TypeId::BIGINT),
            Column("name", TypeId::VARCHAR)
        });
    }
};

TEST_F(TablePersistenceTest, SavesAndLoadsTable) {
    Table original(MakeSchema());

    original.InsertTuple({
        Value(std::int32_t{1}),
        Value(true),
        Value(std::int64_t{9000000000LL}),
        Value(std::string("Alice"))
    });

    original.InsertTuple({
        Value(std::int32_t{2}),
        Value(false),
        Value(std::int64_t{42}),
        Value(std::string("Bob Smith"))
    });

    TablePersistence::Save(original, kTestFile);
    auto loaded = TablePersistence::Load(kTestFile);

    ASSERT_EQ(loaded->GetSchema().GetColumnCount(), 4);
    EXPECT_EQ(loaded->GetSchema().GetColumn(0).GetName(), "id");
    EXPECT_EQ(loaded->GetSchema().GetColumn(1).GetType(), TypeId::BOOLEAN);
    EXPECT_EQ(loaded->GetTupleCount(), 2);

    const auto& first = loaded->GetTuple(0);
    EXPECT_EQ(first.GetValue(0).GetAs<std::int32_t>(), 1);
    EXPECT_TRUE(first.GetValue(1).GetAs<bool>());
    EXPECT_EQ(first.GetValue(2).GetAs<std::int64_t>(), 9000000000LL);
    EXPECT_EQ(first.GetValue(3).GetAs<std::string>(), "Alice");

    const auto& second = loaded->GetTuple(1);
    EXPECT_EQ(second.GetValue(0).GetAs<std::int32_t>(), 2);
    EXPECT_FALSE(second.GetValue(1).GetAs<bool>());
    EXPECT_EQ(second.GetValue(3).GetAs<std::string>(), "Bob Smith");
}

TEST_F(TablePersistenceTest, SavesAndLoadsNullValues) {
    Table original(Schema({
        Column("id", TypeId::INTEGER),
        Column("name", TypeId::VARCHAR)
    }));

    original.InsertTuple({
        Value::Null(TypeId::INTEGER),
        Value::Null(TypeId::VARCHAR)
    });

    TablePersistence::Save(original, kTestFile);
    auto loaded = TablePersistence::Load(kTestFile);

    ASSERT_EQ(loaded->GetTupleCount(), 1);
    EXPECT_TRUE(loaded->GetTuple(0).GetValue(0).IsNull());
    EXPECT_EQ(
        loaded->GetTuple(0).GetValue(0).GetType(),
        TypeId::INTEGER
    );
    EXPECT_TRUE(loaded->GetTuple(0).GetValue(1).IsNull());
    EXPECT_EQ(
        loaded->GetTuple(0).GetValue(1).GetType(),
        TypeId::VARCHAR
    );
}

TEST_F(TablePersistenceTest, SavesAndLoadsEmptyTable) {
    Table original(MakeSchema());

    TablePersistence::Save(original, kTestFile);
    auto loaded = TablePersistence::Load(kTestFile);

    EXPECT_EQ(loaded->GetSchema().GetColumnCount(), 4);
    EXPECT_EQ(loaded->GetTupleCount(), 0);
}

TEST_F(TablePersistenceTest, ThrowsWhenFileDoesNotExist) {
    EXPECT_THROW(
        TablePersistence::Load("file_that_does_not_exist.db"),
        std::runtime_error
    );
}

} // namespace
} // namespace minibus
