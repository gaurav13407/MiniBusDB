#pragma once
#include "types/type_id.h"
#include <string>
namespace minibus {
class Column {
private:
  std::string name_;
  TypeId type_;

public:
  Column(std::string name, TypeId type);
  const std::string &GetName() const;
  TypeId GetType() const;
};
} // namespace minibus
