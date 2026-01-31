#include <catch2/catch_test_macros.hpp>
#include "commands/CommandRegistry.hpp"

using namespace zacta;

// Mock EditorApp for testing
class MockEditorApp
{
};

TEST_CASE("CommandRegistry registration", "[commands]")
{
    CommandRegistry registry;

    SECTION("Register and check existence")
    {
        registry.registerCommand("test.command", [](EditorApp &, const CommandArgs &)
                                 { return CommandResult::ok(); });

        REQUIRE(registry.hasCommand("test.command"));
        REQUIRE_FALSE(registry.hasCommand("nonexistent"));
    }

    SECTION("List commands")
    {
        registry.registerCommand("cmd.one", [](EditorApp &, const CommandArgs &)
                                 { return CommandResult::ok(); });
        registry.registerCommand("cmd.two", [](EditorApp &, const CommandArgs &)
                                 { return CommandResult::ok(); });

        auto commands = registry.listCommands();
        REQUIRE(commands.size() >= 2);
    }

    SECTION("Get command definition")
    {
        registry.registerCommand("test.described", [](EditorApp &, const CommandArgs &)
                                 { return CommandResult::ok(); }, "A test command");

        auto *def = registry.getCommand("test.described");
        REQUIRE(def != nullptr);
        REQUIRE(def->name == "test.described");
        REQUIRE(def->description == "A test command");
    }
}

TEST_CASE("CommandRegistry aliases", "[commands]")
{
    CommandRegistry registry;

    registry.registerCommand("file.save", [](EditorApp &, const CommandArgs &)
                             { return CommandResult::ok("saved"); });
    registry.registerAlias("save", "file.save");

    SECTION("Alias resolves to command")
    {
        REQUIRE(registry.hasCommand("save"));
    }

    SECTION("Get aliased command")
    {
        auto *def = registry.getCommand("save");
        REQUIRE(def != nullptr);
        REQUIRE(def->name == "file.save");
    }
}

TEST_CASE("CommandArgs", "[commands]")
{
    CommandArgs args;
    args.values["name"] = "test";
    args.values["count"] = "42";

    SECTION("Get string value")
    {
        REQUIRE(args.get("name") == "test");
    }

    SECTION("Get with default")
    {
        REQUIRE(args.get("missing", "default") == "default");
    }

    SECTION("Get integer value")
    {
        REQUIRE(args.getInt("count") == 42);
    }

    SECTION("Get integer with default")
    {
        REQUIRE(args.getInt("missing", 10) == 10);
    }

    SECTION("Has key")
    {
        REQUIRE(args.has("name"));
        REQUIRE_FALSE(args.has("missing"));
    }
}

TEST_CASE("CommandResult", "[commands]")
{
    SECTION("Success result")
    {
        auto result = CommandResult::ok("done");
        REQUIRE(result.success);
        REQUIRE(result.message == "done");
    }

    SECTION("Error result")
    {
        auto result = CommandResult::error("failed");
        REQUIRE_FALSE(result.success);
        REQUIRE(result.message == "failed");
    }

    SECTION("Default success")
    {
        auto result = CommandResult::ok();
        REQUIRE(result.success);
        REQUIRE(result.message.empty());
    }
}
