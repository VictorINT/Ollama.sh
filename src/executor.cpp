#include "executor.hpp"

#include <cstdio>
#include <iostream>
#include <sys/wait.h>
#include <string>
#include <vector>

namespace {

enum class CommandAction {
    Run,
    Skip,
    AddFollowUp,
    Quit,
};

// Escape a string for safe use inside single-quoted bash -c argument.
std::string shell_escape(const std::string& s) {
    std::string out = "'";
    for (const char c : s) {
        if (c == '\'') {
            out += "'\\''";
        } else {
            out += c;
        }
    }
    out += "'";
    return out;
}

// Heuristic check for potentially destructive commands.
bool is_dangerous(const std::string& cmd) {
    const std::vector<std::string> patterns = {
        "rm -rf",
        "rm -r ",
        "mkfs",
        " dd ",
        ">/dev/sd",
        "chmod -R /",
        ":(){",
    };

    for (const auto& pattern : patterns) {
        if (cmd.find(pattern) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// Read y/N/a/q from stdin. Default is Skip (N).
CommandAction read_command_action() {
    std::cout << " [y/N/a/q] ";
    std::string answer;
    if (!std::getline(std::cin, answer)) {
        return CommandAction::Quit;
    }

    if (answer.empty()) {
        return CommandAction::Skip;
    }

    const char c = answer[0];
    if (c == 'y' || c == 'Y') {
        return CommandAction::Run;
    }
    if (c == 'a' || c == 'A') {
        return CommandAction::AddFollowUp;
    }
    if (c == 'q' || c == 'Q') {
        return CommandAction::Quit;
    }

    return CommandAction::Skip;
}

// Run one command via bash -c and print stdout/stderr plus exit code.
int run_command(const std::string& cmd) {
    const std::string wrapped = "bash -c " + shell_escape(cmd) + " 2>&1";
    FILE* pipe = popen(wrapped.c_str(), "r");
    if (!pipe) {
        std::cerr << "Failed to run command.\n";
        return -1;
    }

    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        std::cout << buffer;
    }

    const int status = pclose(pipe);
    if (status == -1) {
        return -1;
    }
    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }
    return -1;
}

}  // namespace

ExecutorResult execute_commands(const std::vector<std::string>& commands) {
    for (const auto& cmd : commands) {
        std::cout << "\nRun: " << cmd;
        if (is_dangerous(cmd)) {
            std::cout << "  (warning: potentially destructive)";
        }

        switch (read_command_action()) {
            case CommandAction::Run: {
                const int exit_code = run_command(cmd);
                std::cout << "Exit code: " << exit_code << '\n';
                break;
            }
            case CommandAction::Skip:
                std::cout << "Skipped.\n";
                break;
            case CommandAction::AddFollowUp:
                return ExecutorResult::AddFollowUp;
            case CommandAction::Quit:
                return ExecutorResult::Quit;
        }
    }

    return ExecutorResult::Done;
}

ExecutorResult prompt_session_continue() {
    std::cout << "\n[a]dd follow-up  [q]uit: ";
    std::string answer;
    if (!std::getline(std::cin, answer)) {
        return ExecutorResult::Quit;
    }

    if (!answer.empty() && (answer[0] == 'a' || answer[0] == 'A')) {
        return ExecutorResult::AddFollowUp;
    }

    return ExecutorResult::Quit;
}

std::string read_follow_up() {
    std::cout << "> ";
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "";
    }
    return line;
}
