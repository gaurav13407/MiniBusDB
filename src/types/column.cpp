#include "types/column.h"
#include "types/type_id.h"
#include <string>
#include <utility>


namespace minibus {
    Column::Column(std::string name,TypeId type)
        : name_(std::move(name)),
        type_(type){}

    const std::string& Column::GetName() const{
        return name_;
    }
    TypeId Column::GetType() const{
        return type_;
    }
}


