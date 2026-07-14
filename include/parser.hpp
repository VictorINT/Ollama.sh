#pragma once

#include <string>
#include <vector>

// Extract shell commands from ```bash``` / ```sh``` blocks in an LLM response.
std::vector<std::string> extract_commands(const std::string& response);
