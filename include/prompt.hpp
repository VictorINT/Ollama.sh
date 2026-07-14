#pragma once

#include "context.hpp"
#include "ollama_client.hpp"

#include <string>
#include <vector>

// Build the system prompt sent to Ollama (instructions + system context).
std::string build_system_prompt(const SystemContext& ctx);

// Build the full message list for a one-shot question.
std::vector<ChatMessage> build_chat_messages(const SystemContext& ctx,
                                             const std::string& question);
