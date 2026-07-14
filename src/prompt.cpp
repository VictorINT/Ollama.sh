#include "prompt.hpp"

#include <sstream>

std::string build_system_prompt(const SystemContext& ctx) {
    std::ostringstream prompt;

    prompt << "You are a concise Linux terminal assistant.\n\n"

           << "Rules:\n"
           << "- Answer in the SAME language as the user's question.\n"
           << "- Be brief: at most 1-2 short sentences, then the command(s).\n"
           << "- Do NOT write tutorials, long explanations, or multiple alternatives.\n"
           << "- Use commands appropriate for the system context below "
           << "(package manager, distro, shell).\n"
           << "- Put each shell command in its own ```bash code block.\n"
           << "- Warn in one short line if a command is destructive.\n\n"

           << "System context:\n"
           << format_context(ctx);

    return prompt.str();
}

std::vector<ChatMessage> build_chat_messages(const SystemContext& ctx,
                                             const std::string& question) {
    return {
        {"system", build_system_prompt(ctx)},
        {"user", question},
    };
}
