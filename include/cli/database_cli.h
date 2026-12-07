#pragma once

#include <iosfwd>
#include <memory>
#include <string>
#include <unordered_map>

#include "types/table.h"

namespace minibus {

/**
 * Executes MiniBusDB CLI commands against an in-memory table registry.
 */
class DatabaseCli {
public:
    /**
     * Executes one command line and writes output to `out`.
     * Returns false when the session should terminate (`EXIT`), true otherwise.
     */
    bool Execute(const std::string& raw_input, std::ostream& out);

    /**
     * Runs an interactive prompt loop reading commands from `in` and writing to `out`.
     */
    void Run(std::istream& in, std::ostream& out);

    bool HasTable(const std::string& name) const;
    const Table* GetTable(const std::string& name) const;

private:
    std::unordered_map<std::string, std::unique_ptr<Table>> tables_;

    void HandleCreateTable(const std::string& command, std::ostream& out);
    void HandleInsertInto(const std::string& command, std::ostream& out);
    void HandleSelect(const std::string& command, std::ostream& out) const;
    void HandleSave(const std::string& command, std::ostream& out) const;
    void HandleLoad(const std::string& command, std::ostream& out);
};

}  // namespace minibus
