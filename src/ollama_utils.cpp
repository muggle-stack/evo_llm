#include "llm_engine_impl.h"
#include <stdexcept>
#include <string>

#ifdef USE_HTTP_CLIENT
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#endif

namespace Evo {

#ifdef USE_HTTP_CLIENT

static size_t OllamaWriteCallback(void* contents, size_t size, size_t nmemb, std::string* data) {
    data->append((char*)contents, size * nmemb);
    return size * nmemb;
}

/// Simple HTTP GET helper for Ollama management API
static std::string ollama_get(const std::string& base_url, const std::string& path) {
    // Extract Ollama base (strip /v1 suffix if present)
    std::string base = base_url;
    auto v1_pos = base.rfind("/v1");
    if (v1_pos != std::string::npos && v1_pos == base.length() - 3) {
        base = base.substr(0, v1_pos);
    }

    CURL* curl = curl_easy_init();
    if (!curl) return "";

    std::string response;
    std::string url = base + path;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, OllamaWriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) return "";
    return response;
}

/// Simple HTTP POST helper for Ollama management API
static std::string ollama_post(const std::string& base_url, const std::string& path,
                               const std::string& body) {
    std::string base = base_url;
    auto v1_pos = base.rfind("/v1");
    if (v1_pos != std::string::npos && v1_pos == base.length() - 3) {
        base = base.substr(0, v1_pos);
    }

    CURL* curl = curl_easy_init();
    if (!curl) return "";

    std::string response;
    std::string url = base + path;

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, OllamaWriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 600L);  // Model pull can take a long time

    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) return "";
    return response;
}

#endif  // USE_HTTP_CLIENT

// =============================================================================
// Ollama management methods (implemented via LlmEngine)
// =============================================================================

bool LlmEngine::IsAvailable() const {
#ifdef USE_HTTP_CLIENT
    std::string resp = ollama_get(impl_->config.api_base, "/");
    return resp.find("Ollama") != std::string::npos;
#else
    return false;
#endif
}

std::string LlmEngine::GetVersion() const {
#ifdef USE_HTTP_CLIENT
    std::string resp = ollama_get(impl_->config.api_base, "/api/version");
    if (resp.empty()) return "";
    try {
        auto j = nlohmann::json::parse(resp);
        if (j.contains("version")) return j["version"].get<std::string>();
    } catch (...) {}
    return "";
#else
    return "";
#endif
}

std::vector<std::string> LlmEngine::ListModels() const {
    std::vector<std::string> models;
#ifdef USE_HTTP_CLIENT
    std::string resp = ollama_get(impl_->config.api_base, "/api/tags");
    if (resp.empty()) return models;
    try {
        auto j = nlohmann::json::parse(resp);
        if (j.contains("models") && j["models"].is_array()) {
            for (const auto& m : j["models"]) {
                if (m.contains("name")) {
                    models.push_back(m["name"].get<std::string>());
                }
            }
        }
    } catch (...) {}
#endif
    return models;
}

bool LlmEngine::PullModel(const std::string& model_name) const {
#ifdef USE_HTTP_CLIENT
    nlohmann::json body = {{"name", model_name}};
    std::string resp = ollama_post(impl_->config.api_base, "/api/pull", body.dump());
    return !resp.empty();
#else
    (void)model_name;
    return false;
#endif
}

} // namespace Evo
