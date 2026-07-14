#include "parser.hpp"

#include <cctype>
#include <sstream>
#include <string>
#include <vector>

namespace {

// Strip leading/trailing whitespace.
std::string trim(const std::string& s) {
    const auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Remove optional shell prompt prefix: "$ cmd" or "# cmd".
std::string strip_prompt_prefix(const std::string& line) {
    std::string s = trim(line);
    if (s.size() >= 2 && s[0] == '$' && std::isspace(static_cast<unsigned char>(s[1]))) {
        return trim(s.substr(2));
    }
    if (s.size() >= 2 && s[0] == '#' && std::isspace(static_cast<unsigned char>(s[1]))) {
        return trim(s.substr(2));
    }
    return s;
}

// True if the line is empty or a shell comment (# at start, not "$ #").
bool is_comment_or_empty(const std::string& line) {
    const std::string s = trim(line);
    return s.empty() || s[0] == '#';
}

// Find the next ```bash or ```sh fenced block; returns content between fences.
bool next_code_block(const std::string& text, size_t& pos, std::string& block) {
    const std::string markers[] = {"```bash", "```sh"};

    size_t start = std::string::npos;
    size_t marker_len = 0;

    for (const auto& marker : markers) {
        const size_t found = text.find(marker, pos);
        if (found != std::string::npos && (start == std::string::npos || found < start)) {
            start = found;
            marker_len = marker.size();
        }
    }

    if (start == std::string::npos) {
        return false;
    }

    const size_t content_start = start + marker_len;
    if (content_start < text.size() && text[content_start] == '\n') {
        pos = content_start + 1;
    } else {
        pos = content_start;
    }

    const size_t end = text.find("```", pos);
    if (end == std::string::npos) {
        block = text.substr(pos);
        pos = text.size();
        return true;
    }

    block = text.substr(pos, end - pos);
    pos = end + 3;
    return true;
}

// Split a code block into individual commands (one per non-comment line).
void parse_block(const std::string& block, std::vector<std::string>& commands) {
    std::string line;
    std::istringstream stream(block);

    while (std::getline(stream, line)) {
        const std::string cmd = strip_prompt_prefix(line);
        if (!is_comment_or_empty(cmd)) {
            commands.push_back(cmd);
        }
    }
}

}  // namespace

std::vector<std::string> extract_commands(const std::string& response) {
    std::vector<std::string> commands;
    size_t pos = 0;
    std::string block;

    while (next_code_block(response, pos, block)) {
        parse_block(block, commands);
    }

    return commands;
}
