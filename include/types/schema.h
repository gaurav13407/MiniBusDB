#pragma once 
#include <cstddef>
#include <vector>
#include "types/column.h"

namespace minibus {
    class Schema{
        private:
            std::vector<Column> columns_;
        public:
            explicit Schema(std::vector<Column> columns);

            std::size_t GetColumnCount() const;
            const Column& GetColumn(std::size_t index) const;
    };
}
