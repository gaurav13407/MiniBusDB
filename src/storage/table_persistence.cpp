#include "storage/table_persistence.h"

#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace minibus {
namespace {

template <typename T>
void Write(std::ostream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(T));

    if (!out) {
        throw std::runtime_error("Failed to write database file");
    }
}

template <typename T>
T Read(std::istream& in) {
    T value{};
    in.read(reinterpret_cast<char*>(&value), sizeof(T));

    if (!in) {
        throw std::runtime_error("Invalid or incomplete database file");
    }

    return value;
}

void WriteString(std::ostream& out, const std::string& value) {
    const auto length = static_cast<std::uint64_t>(value.size());
    Write(out, length);

    out.write(value.data(), static_cast<std::streamsize>(value.size()));

    if (!out) {
        throw std::runtime_error("Failed to write database file");
    }
}

std::string ReadString(std::istream& in) {
    const auto length = Read<std::uint64_t>(in);

    if (length > std::string{}.max_size() ||
        length > static_cast<std::uint64_t>(
                     std::numeric_limits<std::streamsize>::max())) {
        throw std::runtime_error("Invalid string length in database file");
    }

    std::string value(static_cast<std::size_t>(length), '\0');

    in.read(value.data(), static_cast<std::streamsize>(length));

    if (!in) {
        throw std::runtime_error("Invalid or incomplete database file");
    }

    return value;
}

bool IsSupportedType(TypeId type) {
    switch (type) {
        case TypeId::BOOLEAN:
        case TypeId::INTEGER:
        case TypeId::BIGINT:
        case TypeId::VARCHAR:
            return true;

        case TypeId::INVALID:
            return false;
    }

    return false;
}

void WriteValue(std::ostream& out, const Value& value) {
    const auto type = static_cast<std::uint8_t>(value.GetType());
    Write(out, type);

    const std::uint8_t is_null = value.IsNull() ? 1 : 0;
    Write(out, is_null);

    if (value.IsNull()) {
        return;
    }

    switch (value.GetType()) {
        case TypeId::BOOLEAN: {
            const std::uint8_t stored =
                value.GetAs<bool>() ? 1 : 0;
            Write(out, stored);
            break;
        }

        case TypeId::INTEGER:
            Write(out, value.GetAs<std::int32_t>());
            break;

        case TypeId::BIGINT:
            Write(out, value.GetAs<std::int64_t>());
            break;

        case TypeId::VARCHAR:
            WriteString(out, value.GetAs<std::string>());
            break;

        case TypeId::INVALID:
            throw std::runtime_error("Cannot save INVALID value type");
    }
}

Value ReadValue(std::istream& in) {
    const auto raw_type = Read<std::uint8_t>(in);
    const auto type = static_cast<TypeId>(raw_type);

    if (!IsSupportedType(type)) {
        throw std::runtime_error("Unsupported value type in database file");
    }

    const auto is_null = Read<std::uint8_t>(in);

    if (is_null > 1) {
        throw std::runtime_error("Invalid NULL flag in database file");
    }

    if (is_null == 1) {
        return Value::Null(type);
    }

    switch (type) {
        case TypeId::BOOLEAN: {
            const auto stored = Read<std::uint8_t>(in);

            if (stored > 1) {
                throw std::runtime_error("Invalid BOOLEAN value in database file");
            }

            return Value(stored == 1);
        }

        case TypeId::INTEGER:
            return Value(Read<std::int32_t>(in));

        case TypeId::BIGINT:
            return Value(Read<std::int64_t>(in));

        case TypeId::VARCHAR:
            return Value(ReadString(in));

        case TypeId::INVALID:
            break;
    }

    throw std::runtime_error("Unsupported value type in database file");
}

} // namespace

void TablePersistence::Save(
    const Table& table,
    const std::string& file_path) {

    std::ofstream out(file_path, std::ios::binary | std::ios::trunc);

    if (!out) {
        throw std::runtime_error("Could not open database file for writing");
    }

    // Schema: column count, then each column's name and type.
    const auto column_count =
        static_cast<std::uint64_t>(table.GetSchema().GetColumnCount());
    Write(out, column_count);

    for (std::size_t i = 0; i < table.GetSchema().GetColumnCount(); ++i) {
        const auto& column = table.GetSchema().GetColumn(i);

        if (!IsSupportedType(column.GetType())) {
            throw std::runtime_error("Cannot save unsupported column type");
        }

        WriteString(out, column.GetName());

        const auto type = static_cast<std::uint8_t>(column.GetType());
        Write(out, type);
    }

    // Rows: row count, then each tuple's values.
    const auto row_count = static_cast<std::uint64_t>(table.GetTupleCount());
    Write(out, row_count);

    for (std::size_t row = 0; row < table.GetTupleCount(); ++row) {
        const auto& tuple = table.GetTuple(row);

        for (std::size_t col = 0; col < tuple.GetValueCount(); ++col) {
            WriteValue(out, tuple.GetValue(col));
        }
    }
}

std::unique_ptr<Table> TablePersistence::Load(
    const std::string& file_path) {

    std::ifstream in(file_path, std::ios::binary);

    if (!in) {
        throw std::runtime_error("Could not open database file for reading");
    }

    // Read schema.
    const auto column_count = Read<std::uint64_t>(in);

    if (column_count > std::vector<Column>{}.max_size()) {
        throw std::runtime_error("Invalid column count in database file");
    }

    std::vector<Column> columns;
    columns.reserve(static_cast<std::size_t>(column_count));

    for (std::uint64_t i = 0; i < column_count; ++i) {
        std::string name = ReadString(in);

        const auto raw_type = Read<std::uint8_t>(in);
        const auto type = static_cast<TypeId>(raw_type);

        if (!IsSupportedType(type)) {
            throw std::runtime_error("Unsupported column type in database file");
        }

        columns.emplace_back(std::move(name), type);
    }

    auto table = std::make_unique<Table>(Schema(std::move(columns)));

    // Read rows and insert them through Table's normal validation.
    const auto row_count = Read<std::uint64_t>(in);

    for (std::uint64_t row = 0; row < row_count; ++row) {
        std::vector<Value> values;
        values.reserve(table->GetSchema().GetColumnCount());

        for (std::size_t col = 0;
             col < table->GetSchema().GetColumnCount();
             ++col) {
            values.push_back(ReadValue(in));
        }

        table->InsertTuple(std::move(values));
    }

    return table;
}

} // namespace minibus
