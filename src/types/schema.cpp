#include <cstddef>
#include <utility>
#include <vector>
#include "types/schema.h"

namespace minibus {
    Schema::Schema(std::vector<Column> columns) : columns_(std::move(columns)){}
    std::size_t Schema::GetColumnCount() const {return columns_.size();}
    const Column& Schema::GetColumn(std::size_t index) const {return columns_.at(index);}
}
