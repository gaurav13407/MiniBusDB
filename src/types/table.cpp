#include "types/table.h"
#include "types/schema.h"
#include <cstddef>
#include <utility>
#include <vector>

namespace minibus {
    Table::Table(Schema schema):schema_(std::move(schema)){}

    void Table::InsertTuple(std::vector<Value>values){
        rows_.emplace_back(schema_,std::move(values));
    }
    std::size_t Table::GetTupleCount() const{
        return rows_.size();
    }

    const Tuple& Table::GetTuple(std::size_t index) const{
        return rows_.at(index);
    }
    const Schema& Table::GetSchema() const{
        return schema_;
    }
}
