#include "context.hpp"
#include "executor.hpp"
#include "ollama_client.hpp"
#include "parser.hpp"
#include "prompt.hpp"
#include "setup_fish.hpp"

#include <cstring>
#include <iostream>
#include <string>

namespace {

struct CliOptions {
    bool help = false;
    bool show_context = false;
    bool no_exec = false;
    bool setup_fish = false;
    std::string question;
    OllamaConfig config;
};

void print_usage() {
    std::cerr
        << "how - AI Linux terminal assistant\n\n"
        << "Usage:\n"
        << "  how \"your question\"\n"
        << "  how --no-exec \"your question\"\n"
        << "  how --host URL --model MODEL \"your question\"\n"
        << "  how --context\n"
        << "  how --setup-fish\n"
        << "  how --help\n\n"
        << "Options:\n"
        << "  --no-exec      Show answer only, do not offer to run commands\n"
        << "  --host URL     Ollama API host (default: http://192.168.1.6:11434)\n"
        << "  --model NAME   Ollama model (default: qwen2.5:7b)\n"
        << "  --context      Print detected system context\n"
        << "  --setup-fish   Install fish shell integration\n"
        << "  --help, -h     Show this help\n\n"
        << "Interactive session (after each answer):\n"
        << "  [y/N/a/q] when asked to run a command\n"
        << "    y = run, N = skip, a = add follow-up, q = quit\n"
        << "  [a/q] after commands to continue the conversation\n\n"
        << "Environment:\n"
        << "  OLLAMA_HOST    Override default Ollama host\n"
        << "  OLLAMA_MODEL   Override default model\n";
}

bool parse_args(int argc, char* argv[], CliOptions& opts) {
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];

        if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
            opts.help = true;
        } else if (std::strcmp(arg, "--context") == 0) {
            opts.show_context = true;
        } else if (std::strcmp(arg, "--no-exec") == 0) {
            opts.no_exec = true;
        } else if (std::strcmp(arg, "--setup-fish") == 0) {
            opts.setup_fish = true;
        } else if (std::strcmp(arg, "--host") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            opts.config.host = argv[++i];
        } else if (std::strcmp(arg, "--model") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            opts.config.model = argv[++i];
        } else if (std::strcmp(arg, "--ask") == 0) {
            if (i + 1 >= argc) {
                return false;
            }
            if (!opts.question.empty()) {
                opts.question += ' ';
            }
            opts.question += argv[++i];
        } else if (arg[0] == '-') {
            return false;
        } else {
            if (!opts.question.empty()) {
                opts.question += ' ';
            }
            opts.question += arg;
        }
    }

    return true;
}

int run_question(const CliOptions& opts) {
    const SystemContext ctx = collect_context();
    std::vector<ChatMessage> messages = {
        {"system", build_system_prompt(ctx)},
        {"user", opts.question},
    };

    while (true) {
        const OllamaResponse response = chat(opts.config, messages);
        if (!response.ok) {
            std::cerr << "Error: " << response.error << '\n';
            return 1;
        }

        std::cout << response.content << '\n';
        messages.push_back({"assistant", response.content});

        ExecutorResult result = ExecutorResult::Done;

        if (!opts.no_exec) {
            const auto commands = extract_commands(response.content);
            if (!commands.empty()) {
                result = execute_commands(commands);
            }
        }

        if (result == ExecutorResult::Quit) {
            return 0;
        }

        if (result == ExecutorResult::Done) {
            result = prompt_session_continue();
            if (result == ExecutorResult::Quit) {
                return 0;
            }
        }

        const std::string follow_up = read_follow_up();
        if (follow_up.empty()) {
            return 0;
        }

        messages.push_back({"user", follow_up});
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    CliOptions opts;
    opts.config = load_ollama_config();

    if (!parse_args(argc, argv, opts)) {
        print_usage();
        return 2;
    }

    if (opts.help) {
        print_usage();
        return 0;
    }

    if (opts.setup_fish) {
        const std::string error = setup_fish();
        if (!error.empty()) {
            std::cerr << "Error: " << error << '\n';
            return 1;
        }
        std::cout << "Fish integration installed.\n"
                  << "Restart your shell or run: source ~/.config/fish/conf.d/how.fish\n";
        return 0;
    }

    if (opts.show_context) {
        const SystemContext ctx = collect_context();
        std::cout << format_context(ctx);
        return 0;
    }

    if (!opts.question.empty()) {
        return run_question(opts);
    }

    print_usage();
    return 2;
}
