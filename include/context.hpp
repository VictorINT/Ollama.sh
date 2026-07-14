#pragma once

#include <string>

// Information about the system where `how` is running.
// Collected locally (no network) and sent to Ollama as system prompt,
// so the model suggests distro-appropriate commands (e.g. apt, not yum).
struct SystemContext {
    std::string pretty_name;      // e.g. "Pop!_OS 24.04 LTS"
    std::string os_id;            // e.g. "pop"
    std::string id_like;          // e.g. "ubuntu debian"
    std::string version;          // e.g. "24.04"
    std::string kernel;           // e.g. "7.0.11-76070011-generic"
    std::string arch;             // e.g. "x86_64"
    std::string shell;            // e.g. "/bin/bash"
    std::string cwd;              // current working directory
    std::string package_manager;  // e.g. "apt" — detected from installed tools
    bool is_root = false;
};

// Read system info and populate the struct above.
SystemContext collect_context();

// Format the struct as human-readable text (for display or LLM prompt).
std::string format_context(const SystemContext& ctx);
