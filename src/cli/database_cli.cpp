#include "cli/database_cli.h"

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include "storage/table_persistence.h"
#include "types/column.h"
#include "types/schema.h"
#include "types/type_id.h"
#include "types/value.h"

namespace minibus {
namespace {

std::string Trim(const std::string& text) {
    const auto start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const auto end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

std::vector<std::string> SplitWhitespace(const std::string& text) {
    std::istringstream stream(text);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        tokens.push_back(std::move(token));
    }
    return tokens;
}

bool HasWhitespace(const std::string& text) {
    for (unsigned char ch : text) {
        if (std::isspace(ch) != 0) {
            return true;
        }
    }
    return false;
}

std::optional<TypeId> ParseTypeId(const std::string& type_name) {
    if (type_name == "BOOLEAN") {
        return TypeId::BOOLEAN;
    }
    if (type_name == "INTEGER") {
        return TypeId::INTEGER;
    }
    if (type_name == "BIGINT") {
        return TypeId::BIGINT;
    }
    if (type_name == "VARCHAR") {
        return TypeId::VARCHAR;
    }
    return std::nullopt;
}

std::optional<std::int64_t> ParseExactInt64(const std::string& token) {
    if (token.empty()) {
        return std::nullopt;
    }

    try {
        std::size_t parsed_chars = 0;
        const long long number = std::stoll(token, &parsed_chars, 10);
        if (parsed_chars != token.size()) {
            return std::nullopt;
        }
        return static_cast<std::int64_t>(number);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

std::optional<std::vector<std::string>> SplitCommaSeparated(
    const std::string& text,
    bool quote_aware) {
    std::vector<std::string> items;
    std::string current;
    bool in_quotes = false;

    for (char ch : text) {
        if (quote_aware && ch == '\'') {
            in_quotes = !in_quotes;
            current.push_back(ch);
            continue;
        }

        if (!in_quotes && ch == ',') {
            std::string trimmed = Trim(current);
            if (trimmed.empty()) {
                return std::nullopt;
            }
            items.push_back(std::move(trimmed));
            current.clear();
            continue;
        }

        current.push_back(ch);
    }

    if (in_quotes) {
        return std::nullopt;
    }

    std::string trimmed = Trim(current);
    if (trimmed.empty()) {
        return std::nullopt;
    }
    items.push_back(std::move(trimmed));
    return items;
}

std::optional<Value> ParseValueToken(const std::string& token, TypeId type) {
    if (token == "NULL") {
        return Value::Null(type);
    }

    switch (type) {
        case TypeId::INTEGER: {
            const auto number = ParseExactInt64(token);
            if (!number.has_value() ||
                *number < std::numeric_limits<std::int32_t>::min() ||
                *number > std::numeric_limits<std::int32_t>::max()) {
                return std::nullopt;
            }
            return Value(static_cast<std::int32_t>(*number));
        }

        case TypeId::BIGINT: {
            const auto number = ParseExactInt64(token);
            if (!number.has_value()) {
                return std::nullopt;
            }
            return Value(*number);
        }

        case TypeId::BOOLEAN:
            if (token == "TRUE") {
                return Value(true);
            }
            if (token == "FALSE") {
                return Value(false);
            }
            return std::nullopt;

        case TypeId::VARCHAR: {
            if (token.size() < 2 || token.front() != '\'' || token.back() != '\'') {
                return std::nullopt;
            }
            if (token.find('\'', 1) != token.size() - 1) {
                return std::nullopt;
            }
            return Value(token.substr(1, token.size() - 2));
        }

        case TypeId::INVALID:
            return std::nullopt;
    }

    return std::nullopt;
}

}  // namespace

bool DatabaseCli::Execute(const std::string& raw_input, std::ostream& out) {
    std::string command = Trim(raw_input);
    if (command.empty()) {
        return true;
    }

    if (command.back() == ';') {
        command.pop_back();
        command = Trim(command);
        if (command.empty()) {
            out << "Unknown command\n";
            return true;
        }
    }

    std::istringstream stream(command);
    std::string first;
    stream >> first;

    if (first == "EXIT") {
        std::string extra;
        if (stream >> extra) {
            out << "Usage: EXIT\n";
            return true;
        }
        return false;
    }

    if (first == "CREATE") {
        HandleCreateTable(command, out);
    } else if (first == "INSERT") {
        HandleInsertInto(command, out);
    } else if (first == "SELECT") {
        HandleSelect(command, out);
    } else if (first == "SAVE") {
        HandleSave(command, out);
    } else if (first == "LOAD") {
        HandleLoad(command, out);
    } else {
        out << "Unknown command\n";
    }

    return true;
}

void DatabaseCli::Run(std::istream& in, std::ostream& out) {
    std::string input;
    while (true) {
        out << "minibus> " << std::flush;
        if (!std::getline(in, input)) {
            break;
        }
        if (!Execute(input, out)) {
            break;
        }
    }
}

bool DatabaseCli::HasTable(const std::string& name) const {
    return tables_.contains(name);
}

const Table* DatabaseCli::GetTable(const std::string& name) const {
    const auto it = tables_.find(name);
    if (it == tables_.end()) {
        return nullptr;
    }
    return it->second.get();
}

void DatabaseCli::HandleCreateTable(const std::string& command, std::ostream& out) {
    std::istringstream stream(command);
    std::string first;
    std::string second;
    stream >> first >> second;

    if (second != "TABLE") {
        out << "Usage: CREATE TABLE <name> (<column> <type>, ...);\n";
        return;
    }

    std::string rest;
    std::getline(stream, rest);
    rest = Trim(rest);

    const auto open_paren = rest.find('(');
    if (open_paren == std::string::npos || rest.back() != ')') {
        out << "Usage: CREATE TABLE <name> (<column> <type>, ...);\n";
        return;
    }

    const std::string table_name = Trim(rest.substr(0, open_paren));
    if (table_name.empty() || HasWhitespace(table_name)) {
        out << "Usage: CREATE TABLE <name> (<column> <type>, ...);\n";
        return;
    }

    if (tables_.contains(table_name)) {
        out << "Table already exists: " << table_name << '\n';
        return;
    }

    const std::string cols_text =
        Trim(rest.substr(open_paren + 1, rest.size() - open_paren - 2));
    if (cols_text.empty()) {
        out << "Invalid column definitions\n";
        return;
    }

    const auto col_defs = SplitCommaSeparated(cols_text, false);
    if (!col_defs.has_value()) {
        out << "Invalid column definitions\n";
        return;
    }

    std::vector<Column> columns;
    std::unordered_set<std::string> seen_names;

    for (const auto& def : *col_defs) {
        const auto parts = SplitWhitespace(def);
        if (parts.size() != 2) {
            out << "Invalid column definitions\n";
            return;
        }

        const std::string& column_name = parts[0];
        const std::string& type_name = parts[1];

        const auto type = ParseTypeId(type_name);
        if (!type.has_value()) {
            out << "Unknown column type: " << type_name << '\n';
            return;
        }

        if (!seen_names.insert(column_name).second) {
            out << "Duplicate column name: " << column_name << '\n';
            return;
        }

        columns.emplace_back(column_name, *type);
    }

    tables_.emplace(table_name, std::make_unique<Table>(Schema(std::move(columns))));
    out << "Created table: " << table_name << '\n';
}

void DatabaseCli::HandleInsertInto(const std::string& command, std::ostream& out) {
    std::istringstream stream(command);
    std::string first;
    std::string second;
    std::string table_name;
    stream >> first >> second >> table_name;

    if (second != "INTO" || table_name.empty()) {
        out << "Usage: INSERT INTO <table> VALUES (<values>);\n";
        return;
    }

    std::string rest;
    std::getline(stream, rest);
    rest = Trim(rest);

    constexpr const char* kValuesKeyword = "VALUES";
    constexpr std::size_t kValuesLen = 6;
    if (rest.rfind(kValuesKeyword, 0) != 0) {
        out << "Usage: INSERT INTO <table> VALUES (<values>);\n";
        return;
    }

    if (rest.size() == kValuesLen ||
        (std::isspace(static_cast<unsigned char>(rest[kValuesLen])) == 0 &&
         rest[kValuesLen] != '(')) {
        out << "Usage: INSERT INTO <table> VALUES (<values>);\n";
        return;
    }

    const std::string after_values = Trim(rest.substr(kValuesLen));
    if (after_values.size() < 2 || after_values.front() != '(' || after_values.back() != ')') {
        out << "Usage: INSERT INTO <table> VALUES (<values>);\n";
        return;
    }

    const auto table_it = tables_.find(table_name);
    if (table_it == tables_.end()) {
        out << "Table does not exist: " << table_name << '\n';
        return;
    }

    const std::string value_text =
        Trim(after_values.substr(1, after_values.size() - 2));
    if (value_text.empty()) {
        out << "Missing values\n";
        return;
    }

    const auto tokens = SplitCommaSeparated(value_text, true);
    const auto& schema = table_it->second->GetSchema();
    if (!tokens.has_value() || tokens->size() != schema.GetColumnCount()) {
        out << "Invalid values for table: " << table_name << '\n';
        return;
    }

    std::vector<Value> values;
    values.reserve(schema.GetColumnCount());
    for (std::size_t i = 0; i < tokens->size(); ++i) {
        const auto parsed = ParseValueToken((*tokens)[i], schema.GetColumn(i).GetType());
        if (!parsed.has_value()) {
            out << "Invalid values for table: " << table_name << '\n';
            return;
        }
        values.push_back(*parsed);
    }

    table_it->second->InsertTuple(std::move(values));
    out << "Inserted row into: " << table_name << '\n';
}

void DatabaseCli::HandleSelect(const std::string& command, std::ostream& out) const {
    const auto tokens = SplitWhitespace(command);
    if (tokens.size() != 4 || tokens[1] != "*" || tokens[2] != "FROM") {
        out << "Usage: SELECT * FROM <name>\n";
        return;
    }

    const std::string& table_name = tokens[3];
    const auto table_it = tables_.find(table_name);
    if (table_it == tables_.end()) {
        out << "Table does not exist: " << table_name << '\n';
        return;
    }

    const Table& table = *table_it->second;
    const Schema& schema = table.GetSchema();

    std::string header;
    for (std::size_t col = 0; col < schema.GetColumnCount(); ++col) {
        if (col > 0) {
            header += " | ";
        }
        header += schema.GetColumn(col).GetName();
    }
    out << header << '\n';
    out << std::string(header.size(), '-') << '\n';

    const std::size_t row_count = table.GetTupleCount();
    for (std::size_t row = 0; row < row_count; ++row) {
        const Tuple& tuple = table.GetTuple(row);
        for (std::size_t col = 0; col < tuple.GetValueCount(); ++col) {
            if (col > 0) {
                out << " | ";
            }
            out << tuple.GetValue(col).ToString();
        }
        out << '\n';
    }

    out << '(' << row_count << (row_count == 1 ? " row)\n" : " rows)\n");
}

void DatabaseCli::HandleSave(const std::string& command, std::ostream& out) const {
    const auto tokens = SplitWhitespace(command);
    if (tokens.size() < 2 || tokens.size() > 3) {
        out << "Usage: SAVE <table> [file_path]\n";
        return;
    }

    const std::string& table_name = tokens[1];
    const std::string file_path =
        (tokens.size() == 3) ? tokens[2] : (table_name + ".db");

    const auto table_it = tables_.find(table_name);
    if (table_it == tables_.end()) {
        out << "Table does not exist: " << table_name << '\n';
        return;
    }

    try {
        TablePersistence::Save(*table_it->second, file_path);
        out << "Saved table " << table_name << " to " << file_path << '\n';
    } catch (const std::exception& e) {
        out << "Failed to save table " << table_name << ": " << e.what() << '\n';
    }
}

void DatabaseCli::HandleLoad(const std::string& command, std::ostream& out) {
    const auto tokens = SplitWhitespace(command);
    if (tokens.size() < 2 || tokens.size() > 3) {
        out << "Usage: LOAD <table> [file_path]\n";
        return;
    }

    const std::string& table_name = tokens[1];
    const std::string file_path =
        (tokens.size() == 3) ? tokens[2] : (table_name + ".db");

    if (tables_.contains(table_name)) {
        out << "Table already exists: " << table_name << '\n';
        return;
    }

    try {
        auto loaded_table = TablePersistence::Load(file_path);
        tables_.emplace(table_name, std::move(loaded_table));
        out << "Loaded table " << table_name << " from " << file_path << '\n';
    } catch (const std::exception& e) {
        out << "Failed to load table " << table_name << ": " << e.what() << '\n';
    }
}

}  // namespace minibus
