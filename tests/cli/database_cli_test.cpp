#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "cli/database_cli.h"

namespace minibus {
namespace {

class DatabaseCliTest : public ::testing::Test {
protected:
    void TearDown() override {
        std::remove("users.db");
        std::remove("custom_users.db");
        std::remove("corrupt.db");
    }

    std::string RunCommand(DatabaseCli& cli, const std::string& command) {
        std::ostringstream out;
        EXPECT_TRUE(cli.Execute(command, out));
        return out.str();
    }
};

TEST_F(DatabaseCliTest, SelectPrintsHeaderRowsAllTypesAndNulls) {
    DatabaseCli cli;

    EXPECT_EQ(
        RunCommand(cli, "CREATE TABLE users (id INTEGER, active BOOLEAN, score BIGINT, name VARCHAR);"),
        "Created table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (1, TRUE, 9000000000, 'Alice');"),
        "Inserted row into: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (2, FALSE, NULL, 'Bob, Jr.');"),
        "Inserted row into: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (NULL, NULL, -42, NULL);"),
        "Inserted row into: users\n");

    const std::string output = RunCommand(cli, "SELECT * FROM users;");
    EXPECT_EQ(
        output,
        "id | active | score | name\n"
        "--------------------------\n"
        "1 | TRUE | 9000000000 | Alice\n"
        "2 | FALSE | NULL | Bob, Jr.\n"
        "NULL | NULL | -42 | NULL\n"
        "(3 rows)\n");
}

TEST_F(DatabaseCliTest, SelectEmptyTablePrintsHeaderAndZeroRows) {
    DatabaseCli cli;

    RunCommand(cli, "CREATE TABLE items (id INTEGER, label VARCHAR);");
    EXPECT_EQ(
        RunCommand(cli, "SELECT * FROM items;"),
        "id | label\n"
        "----------\n"
        "(0 rows)\n");
}

TEST_F(DatabaseCliTest, SaveAndLoadPreservesDataAcrossRestart) {
    {
        DatabaseCli first_session;
        RunCommand(first_session, "CREATE TABLE users (id INTEGER, active BOOLEAN, score BIGINT, name VARCHAR);");
        RunCommand(first_session, "INSERT INTO users VALUES (1, TRUE, 9000000000, 'Alice');");
        RunCommand(first_session, "INSERT INTO users VALUES (2, NULL, -5, NULL);");

        EXPECT_EQ(
            RunCommand(first_session, "SAVE users;"),
            "Saved table users to users.db\n");

        std::ostringstream exit_out;
        EXPECT_FALSE(first_session.Execute("EXIT", exit_out));
        EXPECT_EQ(exit_out.str(), "");
    }

    {
        DatabaseCli restarted_session;
        EXPECT_FALSE(restarted_session.HasTable("users"));

        EXPECT_EQ(
            RunCommand(restarted_session, "LOAD users;"),
            "Loaded table users from users.db\n");
        EXPECT_TRUE(restarted_session.HasTable("users"));

        EXPECT_EQ(
            RunCommand(restarted_session, "SELECT * FROM users;"),
            "id | active | score | name\n"
            "--------------------------\n"
            "1 | TRUE | 9000000000 | Alice\n"
            "2 | NULL | -5 | NULL\n"
            "(2 rows)\n");
    }
}

TEST_F(DatabaseCliTest, SaveAndLoadSupportsExplicitFilePath) {
    {
        DatabaseCli cli;
        RunCommand(cli, "CREATE TABLE users (id INTEGER, name VARCHAR);");
        RunCommand(cli, "INSERT INTO users VALUES (7, 'Ada');");
        EXPECT_EQ(
            RunCommand(cli, "SAVE users custom_users.db"),
            "Saved table users to custom_users.db\n");
    }

    {
        DatabaseCli restarted;
        EXPECT_EQ(
            RunCommand(restarted, "LOAD restored custom_users.db"),
            "Loaded table restored from custom_users.db\n");
        EXPECT_EQ(
            RunCommand(restarted, "SELECT * FROM restored"),
            "id | name\n"
            "---------\n"
            "7 | Ada\n"
            "(1 row)\n");
    }
}

TEST_F(DatabaseCliTest, HandlesMissingTablesAndFiles) {
    DatabaseCli cli;

    EXPECT_EQ(RunCommand(cli, "SELECT * FROM missing;"), "Table does not exist: missing\n");
    EXPECT_EQ(RunCommand(cli, "SAVE missing;"), "Table does not exist: missing\n");
    EXPECT_EQ(
        RunCommand(cli, "LOAD missing no_such_file.db;"),
        "Failed to load table missing: Could not open database file for reading\n");
    EXPECT_EQ(
        RunCommand(cli, "SAVE missing /nonexistent_dir/missing.db;"),
        "Table does not exist: missing\n");

    RunCommand(cli, "CREATE TABLE users (id INTEGER);");
    EXPECT_EQ(
        RunCommand(cli, "SAVE users /nonexistent_dir/users.db;"),
        "Failed to save table users: Could not open database file for writing\n");

    RunCommand(cli, "SAVE users;");
    EXPECT_EQ(RunCommand(cli, "LOAD users;"), "Table already exists: users\n");

    {
        std::ofstream corrupt("corrupt.db", std::ios::binary | std::ios::trunc);
        corrupt << "bad";
    }
    EXPECT_EQ(
        RunCommand(cli, "LOAD broken corrupt.db;"),
        "Failed to load table broken: Invalid or incomplete database file\n");
    EXPECT_FALSE(cli.HasTable("broken"));
}

TEST_F(DatabaseCliTest, HandlesInvalidCommandsAndMalformedValues) {
    DatabaseCli cli;

    EXPECT_EQ(RunCommand(cli, ""), "");
    EXPECT_EQ(RunCommand(cli, "   "), "");
    EXPECT_EQ(RunCommand(cli, "FOOBAR"), "Unknown command\n");
    EXPECT_EQ(RunCommand(cli, ";"), "Unknown command\n");
    EXPECT_EQ(RunCommand(cli, "EXIT extra"), "Usage: EXIT\n");

    EXPECT_EQ(
        RunCommand(cli, "CREATE TABLE"),
        "Usage: CREATE TABLE <name> (<column> <type>, ...);\n");
    EXPECT_EQ(
        RunCommand(cli, "CREATE TABLE users ();"),
        "Invalid column definitions\n");
    EXPECT_EQ(
        RunCommand(cli, "CREATE TABLE users (id);"),
        "Invalid column definitions\n");
    EXPECT_EQ(
        RunCommand(cli, "CREATE TABLE users (id FLOAT);"),
        "Unknown column type: FLOAT\n");
    EXPECT_EQ(
        RunCommand(cli, "CREATE TABLE users (id INTEGER, id VARCHAR);"),
        "Duplicate column name: id\n");

    RunCommand(cli, "CREATE TABLE users (id INTEGER, active BOOLEAN, score BIGINT, name VARCHAR);");
    EXPECT_EQ(RunCommand(cli, "CREATE TABLE users (id INTEGER);"), "Table already exists: users\n");

    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users (1, TRUE, 10, 'Alice');"),
        "Usage: INSERT INTO <table> VALUES (<values>);\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO missing VALUES (1);"),
        "Table does not exist: missing\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES ();"),
        "Missing values\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (1, TRUE);"),
        "Invalid values for table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (12abc, TRUE, 10, 'Alice');"),
        "Invalid values for table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (9999999999, TRUE, 10, 'Alice');"),
        "Invalid values for table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (1, MAYBE, 10, 'Alice');"),
        "Invalid values for table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (1, TRUE, 10.5, 'Alice');"),
        "Invalid values for table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (1, TRUE, 10, Alice);"),
        "Invalid values for table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (1, TRUE, 10, 'Alice);"),
        "Invalid values for table: users\n");
    EXPECT_EQ(
        RunCommand(cli, "INSERT INTO users VALUES (1, TRUE, 10, 'Alice',);"),
        "Invalid values for table: users\n");

    EXPECT_EQ(RunCommand(cli, "SELECT * FROM"), "Usage: SELECT * FROM <name>\n");
    EXPECT_EQ(RunCommand(cli, "SELECT id FROM users"), "Usage: SELECT * FROM <name>\n");
    EXPECT_EQ(RunCommand(cli, "SELECT * FROM users extra"), "Usage: SELECT * FROM <name>\n");
    EXPECT_EQ(RunCommand(cli, "SAVE"), "Usage: SAVE <table> [file_path]\n");
    EXPECT_EQ(RunCommand(cli, "SAVE a b c"), "Usage: SAVE <table> [file_path]\n");
    EXPECT_EQ(RunCommand(cli, "LOAD"), "Usage: LOAD <table> [file_path]\n");
    EXPECT_EQ(RunCommand(cli, "LOAD a b c"), "Usage: LOAD <table> [file_path]\n");
}

TEST_F(DatabaseCliTest, InteractiveRunLoopsUntilExit) {
    DatabaseCli cli;
    std::istringstream in(
        "CREATE TABLE t (id INTEGER, name VARCHAR);\n"
        "INSERT INTO t VALUES (1, 'one');\n"
        "SELECT * FROM t;\n"
        "EXIT\n");
    std::ostringstream out;

    cli.Run(in, out);

    const std::string expected =
        "minibus> Created table: t\n"
        "minibus> Inserted row into: t\n"
        "minibus> id | name\n"
        "---------\n"
        "1 | one\n"
        "(1 row)\n"
        "minibus> ";
    EXPECT_EQ(out.str(), expected);
}

}  // namespace
}  // namespace minibus
