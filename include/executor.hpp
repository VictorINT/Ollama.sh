#pragma once

#include <string>
#include <vector>

// Result of the command confirmation loop or session prompt.
enum class ExecutorResult {
    Done,        // Finished; caller may offer another follow-up round
    AddFollowUp, // User wants to add a follow-up message
    Quit,        // User wants to end the session
};

// Ask the user to confirm and optionally run extracted shell commands.
// Press a during [y/N/a/q] to add a follow-up instead of running/skipping.
ExecutorResult execute_commands(const std::vector<std::string>& commands);

// After a response, ask whether to add a follow-up or quit.
ExecutorResult prompt_session_continue();

// Read a follow-up message from stdin.
std::string read_follow_up();
