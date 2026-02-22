#pragma once

#include "llm_api.hpp"
#include "internal/llm_backend.h"
#include "backends/openai_backend.h"
#include <mutex>
#include <atomic>

namespace Evo {

struct LlmEngine::Impl {
    LlmConfig config;
    std::unique_ptr<ILlmBackend> backend;
    bool initialized = false;
    std::mutex mutex;

    // Metrics
    std::atomic<double> last_latency_ms{0.0};
    std::atomic<int> total_inferences{0};

    void ensure_initialized() {
        if (!initialized) {
            OpenAIBackend::Config bc;
            bc.model = config.model;
            bc.api_base = config.api_base;
            bc.api_key = config.api_key;
            bc.connect_timeout_s = config.connect_timeout_s;
            bc.request_timeout_s = config.request_timeout_s;

            backend = std::make_unique<OpenAIBackend>(bc);
            backend->initialize();
            initialized = true;
        }
    }

    ChatParams build_params(const std::string& tools_json = "") const {
        ChatParams params;
        params.max_tokens = config.max_tokens;
        params.temperature = config.temperature;
        params.top_p = config.top_p;
        params.stop = config.stop;
        params.response_format = config.response_format;
        params.tool_choice = config.tool_choice;
        params.frequency_penalty = config.frequency_penalty;
        params.presence_penalty = config.presence_penalty;
        params.seed = config.seed;
        params.tools_json = tools_json;
        return params;
    }
};

} // namespace Evo
