#pragma once
#include <cstddef>
#include <vector>
#include "types/schema.h"
#include "types/value.h"

namespace minibus {
    class Tuple{
        private:
            const Schema& schema_;
            std::vector<Value> values_;
        public:
            Tuple(const Schema& schema, std::vector<Value> values);
            std::size_t GetValueCount() const;
            const Value& GetValue(std::size_t index) const;
    };
}
