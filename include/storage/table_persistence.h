#pragma once 
#include <memory>
#include <string>

#include "types/table.h"

namespace minibus {
    class TablePersistence{
        public:
            static void Save(const Table& table, const std::string& file_path);

            static std::unique_ptr<Table> Load(const std::string& file_path);
    };
}
