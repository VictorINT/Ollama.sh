#pragma once

#include <string>
#include <vector>

// Configuration for the Ollama HTTP API.
// Defaults can be overridden via env (OLLAMA_HOST, OLLAMA_MODEL) or CLI flags later.
struct OllamaConfig {
    std::string host = "http://192.168.1.6:11434";
    std::string model = "qwen2.5:7b";
};

// A single chat message (system / user / assistant).
struct ChatMessage {
    std::string role;
    std::string content;
};

// Result of a chat request.
struct OllamaResponse {
    bool ok = false;
    std::string content;  // assistant reply text
    std::string error;    // set when ok == false
};

// Load host/model from environment variables, falling back to struct defaults.
OllamaConfig load_ollama_config();

// Send a non-streaming POST /api/chat request and return the assistant reply.
OllamaResponse chat(const OllamaConfig& config, const std::vector<ChatMessage>& messages);
