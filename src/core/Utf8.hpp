#pragma once

#include <string>
#include <utility>
#include <vector>

namespace zacta::utf8 {

// Get byte length of UTF-8 character from first byte
inline int charLen(unsigned char c) {
  if ((c & 0x80) == 0)
    return 1;
  if ((c & 0xE0) == 0xC0)
    return 2;
  if ((c & 0xF0) == 0xE0)
    return 3;
  if ((c & 0xF8) == 0xF0)
    return 4;
  return 1;
}

// Count UTF-8 characters in a string
inline int charCount(const std::string &str) {
  int count = 0;
  size_t i = 0;
  while (i < str.size()) {
    int len = charLen(static_cast<unsigned char>(str[i]));
    i += static_cast<size_t>(len);
    count++;
  }
  return count;
}

// Move to next character position (returns byte offset)
inline int nextCharPos(const std::string &str, int bytePos) {
  if (bytePos < 0 || bytePos >= static_cast<int>(str.size()))
    return static_cast<int>(str.size());
  int len =
      charLen(static_cast<unsigned char>(str[static_cast<size_t>(bytePos)]));
  return std::min(bytePos + len, static_cast<int>(str.size()));
}

// Move to previous character position (returns byte offset)
inline int prevCharPos(const std::string &str, int bytePos) {
  if (bytePos <= 0)
    return 0;
  // Move back one byte, then skip continuation bytes (10xxxxxx)
  int pos = bytePos - 1;
  while (pos > 0 && (static_cast<unsigned char>(str[static_cast<size_t>(pos)]) &
                     0xC0) == 0x80) {
    pos--;
  }
  return pos;
}

// Convert byte offset to character index
inline int byteToCharIndex(const std::string &str, int byteOffset) {
  int charIdx = 0;
  size_t i = 0;
  while (i < str.size() && static_cast<int>(i) < byteOffset) {
    int len = charLen(static_cast<unsigned char>(str[i]));
    i += static_cast<size_t>(len);
    charIdx++;
  }
  return charIdx;
}

// Extract UTF-8 characters from a string, returning vector of (char_string,
// byte_offset)
inline std::vector<std::pair<std::string, size_t>>
chars(const std::string &str) {
  std::vector<std::pair<std::string, size_t>> result;
  size_t i = 0;
  while (i < str.size()) {
    int len = charLen(static_cast<unsigned char>(str[i]));
    if (i + len <= str.size()) {
      result.emplace_back(str.substr(i, static_cast<size_t>(len)), i);
    }
    i += static_cast<size_t>(len);
  }
  return result;
}

} // namespace zacta::utf8
