#include "commands/builtins/Common.hpp"

namespace zacta {

void registerSearchCommands(EditorApp &app, CommandRegistry &registry) {
  // Help and UI commands
  registry.registerCommand(
      "help.keybindings",
      [](EditorApp &a, const CommandArgs &) {
        std::vector<std::pair<std::string, std::string>> bindings;
        for (const auto &binding : a.keymap().bindings()) {
          bindings.push_back({binding.keyChord, binding.command});
        }
        a.layout().updateKeybindingsModal(bindings);
        a.layout().showKeybindingsModal();
        return CommandResult::ok();
      },
      "Show keybindings help");

  registry.registerCommand(
      "help.close",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().hideModal();
        return CommandResult::ok();
      },
      "Close help modal");

  registry.registerCommand(
      "command_palette.show",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().showCommandPalette(a.commands(),
                                      [&a](const std::string &cmd) {
                                        auto result = a.commands().execute(cmd);
                                        if (!result.success) {
                                          a.showError(result.message);
                                        } else if (!result.message.empty()) {
                                          a.showMessage(result.message);
                                        }
                                      });
        return CommandResult::ok();
      },
      "Show command palette");

  registry.registerCommand(
      "command_palette.hide",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().hideCommandPalette();
        return CommandResult::ok();
      },
      "Hide command palette");

  registry.registerCommand(
      "tab_switcher.show",
      [](EditorApp &a, const CommandArgs &) {
        std::vector<std::pair<std::string,
                              std::vector<std::pair<std::string, std::string>>>>
            tabsInfo;

        const auto &tabs = a.workspace().tabs();
        for (const auto &tab : tabs) {
          std::vector<std::pair<std::string, std::string>> buffers;
          for (const auto &buffer : tab.buffers) {
            if (buffer) {
              std::string name = buffer->name();
              std::string path =
                  buffer->hasFilePath() ? buffer->filePath().string() : "";
              buffers.push_back({name, path});
            }
          }
          tabsInfo.push_back({tab.name, buffers});
        }

        size_t currentTab = a.workspace().currentTabIndex();
        size_t currentBuffer = a.workspace().currentTab().activeBufferIndex;

        a.layout().showTabSwitcher(tabsInfo, currentTab, currentBuffer,
                                   [&a](size_t tabIndex, size_t bufferIndex) {
                                     const auto &tabs = a.workspace().tabs();
                                     if (tabIndex < tabs.size()) {
                                       a.workspace().switchToTab(
                                           tabs[tabIndex].id);
                                       auto &tab = a.workspace().currentTab();
                                       if (bufferIndex < tab.buffers.size()) {
                                         tab.activeBufferIndex = bufferIndex;
                                       }
                                     }
                                   });
        return CommandResult::ok();
      },
      "Show tab/buffer switcher");

  registry.registerCommand(
      "tab_switcher.hide",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().hideTabSwitcher();
        return CommandResult::ok();
      },
      "Hide tab switcher");

  registry.registerCommand(
      "goto_line.show",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        int currentLine = buffer ? buffer->cursorLine() + 1 : 1;
        int totalLines = buffer ? static_cast<int>(buffer->lineCount()) : 1;

        a.layout().showGotoLine(currentLine, totalLines, [&a](int lineNumber) {
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            buf->clearSelection();
            buf->setCursorLine(lineNumber - 1);
            buf->setCursorCol(0);
          }
          a.layout().hideGotoLine();
        });
        return CommandResult::ok();
      },
      "Go to specific line number");

  registry.registerCommand(
      "goto_line.hide",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().hideGotoLine();
        return CommandResult::ok();
      },
      "Hide go to line modal");

  // Search commands
  registry.registerCommand(
      "search.show",
      [](EditorApp &a, const CommandArgs &) {
        auto buffer = a.workspace().currentBuffer();
        if (!buffer)
          return CommandResult::ok();

        auto searchCallback = [&a](const std::string &query, bool caseSensitive,
                                   bool wholeWord) {
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            buf->search(query, caseSensitive, wholeWord);
            a.layout().updateSearchMatchInfo(buf->currentMatchIndex() + 1,
                                             buf->totalMatches());
          }
        };

        auto findNextCallback = [&a](const std::string &query,
                                     bool caseSensitive, bool wholeWord) {
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            if (buf->totalMatches() == 0) {
              buf->search(query, caseSensitive, wholeWord);
            } else {
              buf->findNext();
            }
            a.layout().updateSearchMatchInfo(buf->currentMatchIndex() + 1,
                                             buf->totalMatches());
          }
        };

        auto findPrevCallback = [&a](const std::string &query,
                                     bool caseSensitive, bool wholeWord) {
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            if (buf->totalMatches() == 0) {
              buf->search(query, caseSensitive, wholeWord);
            } else {
              buf->findPrev();
            }
            a.layout().updateSearchMatchInfo(buf->currentMatchIndex() + 1,
                                             buf->totalMatches());
          }
        };

        auto replaceCallback = [&a](const std::string &query,
                                    const std::string &replacement) {
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            buf->replaceOne(replacement);
            a.layout().updateSearchMatchInfo(buf->currentMatchIndex() + 1,
                                             buf->totalMatches());
          }
        };

        auto replaceAllCallback = [&a](const std::string &query,
                                       const std::string &replacement) {
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            buf->replaceAll(query, replacement, false, false);
            a.layout().updateSearchMatchInfo(0, 0);
          }
        };

        auto closeCallback = [&a]() {
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            buf->clearSearch();
          }
        };

        a.layout().showSearchModal(searchCallback, findNextCallback,
                                   findPrevCallback, replaceCallback,
                                   replaceAllCallback, closeCallback);

        return CommandResult::ok();
      },
      "Show search modal");

  registry.registerCommand(
      "search.hide",
      [](EditorApp &a, const CommandArgs &) {
        auto buf = a.workspace().currentBuffer();
        if (buf) {
          buf->clearSearch();
        }
        a.layout().hideSearchModal();
        return CommandResult::ok();
      },
      "Hide search modal");

  // Global search commands
  registry.registerCommand(
      "global_search.show",
      [](EditorApp &a, const CommandArgs &) {
        if (!a.workspace().isWorkspaceOpen()) {
          return CommandResult::ok();
        }

        auto searchCallback = [&a](const std::string &query, bool caseSensitive,
                                   bool wholeWord) {
          a.layout().setGlobalSearching(true);
          auto results =
              a.workspace().searchInFiles(query, caseSensitive, wholeWord);

          std::vector<Layout::GlobalSearchResult> layoutResults;
          for (const auto &r : results) {
            Layout::GlobalSearchResult lr;
            lr.filePath = r.filePath;
            lr.fileName = r.fileName;
            lr.line = r.line;
            lr.col = r.col;
            lr.lineContent = r.lineContent;
            lr.matchText = r.matchText;
            layoutResults.push_back(lr);
          }
          a.layout().setGlobalSearchResults(layoutResults);
        };

        auto openResultCallback = [&a](const std::string &filePath, int line,
                                       int col) {
          a.workspace().openFile(filePath);
          auto buf = a.workspace().currentBuffer();
          if (buf) {
            buf->setCursorLine(line);
            buf->setCursorCol(col);
          }
          a.layout().hideGlobalSearchModal();
          a.layout().focusEditor();
        };

        a.layout().showGlobalSearchModal(searchCallback, openResultCallback);
        return CommandResult::ok();
      },
      "Search in all files");

  registry.registerCommand(
      "global_search.hide",
      [](EditorApp &a, const CommandArgs &) {
        a.layout().hideGlobalSearchModal();
        return CommandResult::ok();
      },
      "Hide global search modal");
}

} // namespace zacta
