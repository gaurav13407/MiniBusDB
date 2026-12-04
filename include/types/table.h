#pragma once
#include "types/schema.h"
#include "types/tuple.h"
#include "types/value.h"
#include <cstddef>
#include <vector>

namespace minibus {
    class Table{
        private:
            Schema schema_;
            std::vector<Tuple> rows_;
        public:
            explicit Table(Schema schema);

            void InsertTuple(std::vector<Value> values);
            std::size_t GetTupleCount() const;
            const Tuple& GetTuple(std::size_t index) const;
            Table(const Table&) = delete;
            Table& operator=(const Table&) = delete;
            Table(Table&&) = delete;
            Table& operator=(Table&&) = delete;
            const Schema& GetSchema() const;
    };
}
