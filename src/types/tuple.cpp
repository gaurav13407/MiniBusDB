#include "types/tuple.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

namespace minibus {

Tuple::Tuple(const Schema& schema, std::vector<Value> values)
    : schema_(schema), values_(std::move(values)) {

    if (values_.size() != schema_.GetColumnCount()) {
        throw std::invalid_argument(
            "Tuple value count does not match schema");
    }

    for (std::size_t i = 0; i < values_.size(); ++i) {
        if (!values_[i].IsNull() &&
            values_[i].GetType() != schema_.GetColumn(i).GetType()) {
            throw std::invalid_argument(
                "Tuple value type does not match schema");
        }
    }
}

std::size_t Tuple::GetValueCount() const {
    return values_.size();
}

const Value& Tuple::GetValue(std::size_t index) const {
    return values_.at(index);
}

} // namespace minibus
