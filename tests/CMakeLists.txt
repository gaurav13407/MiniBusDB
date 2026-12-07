add_executable(minibus_tests
    test_main.cpp
    types/type_id_test.cpp
    types/value_test.cpp
    types/column_test.cpp
    types/schema_test.cpp
    types/tuple_test.cpp
    types/tabel_test.cpp
    storage/table_persistence_test.cpp
    cli/database_cli_test.cpp
)

target_link_libraries(minibus_tests
    PRIVATE
        minibus
        GTest::gtest_main
)

include(GoogleTest)

gtest_discover_tests(minibus_tests)
