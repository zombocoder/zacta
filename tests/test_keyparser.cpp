#include <catch2/catch_test_macros.hpp>
#include "input/KeyParser.hpp"

using namespace zacta;

TEST_CASE("KeyParser parses simple keys", "[keyparser]")
{
    SECTION("Single letter")
    {
        auto event = KeyParser::parse("a");
        REQUIRE(event.has_value());
        REQUIRE(event->key == Key::Char);
        REQUIRE(event->character == "a");
        REQUIRE(event->mods == Modifier::None);
    }

    SECTION("Uppercase letter")
    {
        auto event = KeyParser::parse("A");
        REQUIRE(event.has_value());
        REQUIRE(event->key == Key::Char);
        REQUIRE(event->character == "a"); // Normalized to lowercase
    }

    SECTION("Special key names")
    {
        auto escape = KeyParser::parse("escape");
        REQUIRE(escape.has_value());
        REQUIRE(escape->key == Key::Escape);

        auto enter = KeyParser::parse("enter");
        REQUIRE(enter.has_value());
        REQUIRE(enter->key == Key::Enter);

        auto tab = KeyParser::parse("tab");
        REQUIRE(tab.has_value());
        REQUIRE(tab->key == Key::Tab);
    }

    SECTION("Arrow keys")
    {
        auto up = KeyParser::parse("up");
        REQUIRE(up.has_value());
        REQUIRE(up->key == Key::Up);

        auto down = KeyParser::parse("down");
        REQUIRE(down.has_value());
        REQUIRE(down->key == Key::Down);
    }

    SECTION("Function keys")
    {
        auto f1 = KeyParser::parse("f1");
        REQUIRE(f1.has_value());
        REQUIRE(f1->key == Key::F1);

        auto f12 = KeyParser::parse("f12");
        REQUIRE(f12.has_value());
        REQUIRE(f12->key == Key::F12);
    }
}

TEST_CASE("KeyParser parses modifiers", "[keyparser]")
{
    SECTION("Ctrl modifier")
    {
        auto event = KeyParser::parse("ctrl+s");
        REQUIRE(event.has_value());
        REQUIRE(event->key == Key::Char);
        REQUIRE(event->character == "s");
        REQUIRE(hasModifier(event->mods, Modifier::Ctrl));
    }

    SECTION("Alt modifier")
    {
        auto event = KeyParser::parse("alt+x");
        REQUIRE(event.has_value());
        REQUIRE(hasModifier(event->mods, Modifier::Alt));
    }

    SECTION("Shift modifier")
    {
        auto event = KeyParser::parse("shift+a");
        REQUIRE(event.has_value());
        REQUIRE(hasModifier(event->mods, Modifier::Shift));
    }

    SECTION("Multiple modifiers")
    {
        auto event = KeyParser::parse("ctrl+shift+s");
        REQUIRE(event.has_value());
        REQUIRE(hasModifier(event->mods, Modifier::Ctrl));
        REQUIRE(hasModifier(event->mods, Modifier::Shift));
    }

    SECTION("Modifier with special key")
    {
        auto event = KeyParser::parse("ctrl+enter");
        REQUIRE(event.has_value());
        REQUIRE(event->key == Key::Enter);
        REQUIRE(hasModifier(event->mods, Modifier::Ctrl));
    }
}

TEST_CASE("KeyParser matches events", "[keyparser]")
{
    KeyEvent event;
    event.key = Key::Char;
    event.character = 's';
    event.mods = Modifier::Ctrl;

    SECTION("Exact match")
    {
        REQUIRE(KeyParser::matches(event, "ctrl+s"));
    }

    SECTION("Case insensitive")
    {
        REQUIRE(KeyParser::matches(event, "Ctrl+S"));
        REQUIRE(KeyParser::matches(event, "CTRL+s"));
    }

    SECTION("No match with different key")
    {
        REQUIRE_FALSE(KeyParser::matches(event, "ctrl+a"));
    }

    SECTION("No match with different modifier")
    {
        REQUIRE_FALSE(KeyParser::matches(event, "alt+s"));
    }

    SECTION("No match with missing modifier")
    {
        REQUIRE_FALSE(KeyParser::matches(event, "s"));
    }
}

TEST_CASE("KeyParser handles invalid input", "[keyparser]")
{
    SECTION("Empty string")
    {
        auto event = KeyParser::parse("");
        REQUIRE_FALSE(event.has_value());
    }

    SECTION("Invalid key name")
    {
        auto event = KeyParser::parse("invalidkey");
        REQUIRE_FALSE(event.has_value());
    }

    SECTION("Modifier only")
    {
        auto event = KeyParser::parse("ctrl+");
        REQUIRE_FALSE(event.has_value());
    }
}

TEST_CASE("KeyEvent toString", "[keyparser]")
{
    SECTION("Simple key")
    {
        KeyEvent event;
        event.key = Key::Char;
        event.character = 'a';
        event.mods = Modifier::None;

        REQUIRE(event.toString() == "a");
    }

    SECTION("Key with modifier")
    {
        KeyEvent event;
        event.key = Key::Char;
        event.character = 's';
        event.mods = Modifier::Ctrl;

        REQUIRE(event.toString() == "ctrl+s");
    }

    SECTION("Special key")
    {
        KeyEvent event;
        event.key = Key::Enter;
        event.mods = Modifier::None;

        REQUIRE(event.toString() == "enter");
    }
}
