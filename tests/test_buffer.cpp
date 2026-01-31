#include <catch2/catch_test_macros.hpp>
#include "text/Buffer.hpp"

using namespace zacta;

TEST_CASE("Buffer initialization", "[buffer]")
{
    Buffer buffer(1);

    SECTION("New buffer has one empty line")
    {
        REQUIRE(buffer.lineCount() == 1);
        REQUIRE(buffer.line(0).empty());
    }

    SECTION("New buffer is not dirty")
    {
        REQUIRE_FALSE(buffer.isDirty());
    }

    SECTION("New buffer has cursor at origin")
    {
        REQUIRE(buffer.cursorLine() == 0);
        REQUIRE(buffer.cursorCol() == 0);
    }

    SECTION("New buffer has no file path")
    {
        REQUIRE_FALSE(buffer.hasFilePath());
    }
}

TEST_CASE("Buffer text insertion", "[buffer]")
{
    Buffer buffer(1);

    SECTION("Insert single character")
    {
        buffer.insertChar("a");
        REQUIRE(buffer.line(0) == "a");
        REQUIRE(buffer.cursorCol() == 1);
        REQUIRE(buffer.isDirty());
    }

    SECTION("Insert string")
    {
        buffer.insertText("hello");
        REQUIRE(buffer.line(0) == "hello");
        REQUIRE(buffer.cursorCol() == 5);
    }

    SECTION("Insert newline creates new line")
    {
        buffer.insertText("hello");
        buffer.insertNewline();
        buffer.insertText("world");

        REQUIRE(buffer.lineCount() == 2);
        REQUIRE(buffer.line(0) == "hello");
        REQUIRE(buffer.line(1) == "world");
        REQUIRE(buffer.cursorLine() == 1);
        REQUIRE(buffer.cursorCol() == 5);
    }

    SECTION("Insert in middle of line")
    {
        buffer.insertText("helloworld");
        buffer.setCursorCol(5);
        buffer.insertText(" ");

        REQUIRE(buffer.line(0) == "hello world");
    }
}

TEST_CASE("Buffer deletion", "[buffer]")
{
    Buffer buffer(1);
    buffer.insertText("hello world");

    SECTION("Backspace at end of line")
    {
        buffer.backspace();
        REQUIRE(buffer.line(0) == "hello worl");
        REQUIRE(buffer.cursorCol() == 10);
    }

    SECTION("Backspace at beginning does nothing on first line")
    {
        buffer.setCursorCol(0);
        buffer.backspace();
        REQUIRE(buffer.line(0) == "hello world");
        REQUIRE(buffer.cursorCol() == 0);
    }

    SECTION("Backspace joins lines")
    {
        buffer.insertNewline();
        buffer.insertText("test");
        REQUIRE(buffer.lineCount() == 2);

        buffer.setCursorCol(0);
        buffer.backspace();

        REQUIRE(buffer.lineCount() == 1);
        REQUIRE(buffer.line(0) == "hello worldtest");
    }

    SECTION("Delete forward")
    {
        buffer.setCursorCol(5);
        buffer.deleteForward();
        REQUIRE(buffer.line(0) == "helloworld");
    }

    SECTION("Delete at end of line joins with next")
    {
        buffer.insertNewline();
        buffer.insertText("test");
        buffer.setCursorLine(0);
        buffer.setCursorCol(11); // End of "hello world"
        buffer.deleteForward();

        REQUIRE(buffer.lineCount() == 1);
        REQUIRE(buffer.line(0) == "hello worldtest");
    }
}

TEST_CASE("Buffer cursor movement", "[buffer]")
{
    Buffer buffer(1);
    buffer.insertText("hello\nworld\ntest");

    SECTION("Move cursor down")
    {
        buffer.setCursorLine(0);
        buffer.moveCursor(0, 1);
        REQUIRE(buffer.cursorLine() == 1);
    }

    SECTION("Move cursor up")
    {
        buffer.setCursorLine(1);
        buffer.moveCursor(0, -1);
        REQUIRE(buffer.cursorLine() == 0);
    }

    SECTION("Move cursor right")
    {
        buffer.setCursorLine(0);
        buffer.setCursorCol(0);
        buffer.moveCursor(1, 0);
        REQUIRE(buffer.cursorCol() == 1);
    }

    SECTION("Move cursor left")
    {
        buffer.setCursorLine(0);
        buffer.setCursorCol(3);
        buffer.moveCursor(-1, 0);
        REQUIRE(buffer.cursorCol() == 2);
    }

    SECTION("Cursor wraps to next line at end")
    {
        buffer.setCursorLine(0);
        buffer.setCursorCol(5); // End of "hello"
        buffer.moveCursor(1, 0);
        REQUIRE(buffer.cursorLine() == 1);
        REQUIRE(buffer.cursorCol() == 0);
    }

    SECTION("Cursor wraps to previous line at start")
    {
        buffer.setCursorLine(1);
        buffer.setCursorCol(0);
        buffer.moveCursor(-1, 0);
        REQUIRE(buffer.cursorLine() == 0);
        REQUIRE(buffer.cursorCol() == 5); // End of "hello"
    }
}

TEST_CASE("Buffer undo/redo", "[buffer]")
{
    Buffer buffer(1);

    SECTION("Undo insert")
    {
        buffer.insertText("hello");
        REQUIRE(buffer.line(0) == "hello");

        buffer.undo();
        REQUIRE(buffer.line(0).empty());
    }

    SECTION("Redo after undo")
    {
        buffer.insertText("hello");
        buffer.undo();
        buffer.redo();
        REQUIRE(buffer.line(0) == "hello");
    }

    SECTION("Multiple undo")
    {
        buffer.insertText("a");
        buffer.insertText("b");
        buffer.insertText("c");

        buffer.undo();
        buffer.undo();

        // This test verifies basic undo functionality
        REQUIRE(buffer.line(0).length() < 3);
    }
}

TEST_CASE("Buffer content operations", "[buffer]")
{
    Buffer buffer(1);
    buffer.insertText("line1\nline2\nline3");

    SECTION("Get full content")
    {
        std::string content = buffer.content();
        REQUIRE(content == "line1\nline2\nline3");
    }

    SECTION("Set content replaces all")
    {
        buffer.setContent("new content");
        REQUIRE(buffer.lineCount() == 1);
        REQUIRE(buffer.line(0) == "new content");
    }
}
