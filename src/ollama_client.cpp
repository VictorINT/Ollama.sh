#include "ollama_client.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <cstdlib>
#include <sstream>
#include <string>

namespace {

// libcurl write callback: append response body chunks into a std::string.
size_t write_callback(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* out = static_cast<std::string*>(userdata);
    const size_t total = size * nmemb;
    out->append(ptr, total);
    return total;
}

// Strip trailing slashes so we can append "/api/chat" safely.
std::string normalize_host(std::string host) {
    while (!host.empty() && host.back() == '/') {
        host.pop_back();
    }
    return host;
}

std::string getenv_or(const char* name, const std::string& fallback) {
    if (const char* value = std::getenv(name)) {
        if (value[0] != '\0') {
            return value;
        }
    }
    return fallback;
}

OllamaResponse make_error(const std::string& message) {
    OllamaResponse response;
    response.ok = false;
    response.error = message;
    return response;
}

}  // namespace

OllamaConfig load_ollama_config() {
    OllamaConfig config;
    config.host = getenv_or("OLLAMA_HOST", config.host);
    config.model = getenv_or("OLLAMA_MODEL", config.model);
    return config;
}

OllamaResponse chat(const OllamaConfig& config, const std::vector<ChatMessage>& messages) {
    if (messages.empty()) {
        return make_error("no messages to send");
    }

    nlohmann::json payload;
    payload["model"] = config.model;
    payload["stream"] = false;

    nlohmann::json msg_array = nlohmann::json::array();
    for (const auto& msg : messages) {
        msg_array.push_back({
            {"role", msg.role},
            {"content", msg.content},
        });
    }
    payload["messages"] = msg_array;

    const std::string url = normalize_host(config.host) + "/api/chat";
    const std::string body = payload.dump();

    std::string response_body;
    long http_code = 0;

    CURL* curl = curl_easy_init();
    if (!curl) {
        return make_error("failed to initialize libcurl");
    }

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);

    const CURLcode result = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (result != CURLE_OK) {
        return make_error(std::string("curl error: ") + curl_easy_strerror(result));
    }

    if (http_code < 200 || http_code >= 300) {
        std::ostringstream err;
        err << "HTTP " << http_code;
        if (!response_body.empty()) {
            err << ": " << response_body;
        }
        return make_error(err.str());
    }

    try {
        const nlohmann::json json = nlohmann::json::parse(response_body);
        if (!json.contains("message") || !json["message"].contains("content")) {
            return make_error("unexpected Ollama response format");
        }

        OllamaResponse response;
        response.ok = true;
        response.content = json["message"]["content"].get<std::string>();
        return response;
    } catch (const nlohmann::json::exception& e) {
        return make_error(std::string("JSON parse error: ") + e.what());
    }
}
