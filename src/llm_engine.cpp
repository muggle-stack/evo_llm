#include "llm_engine_impl.h"
#include <chrono>

namespace Evo {

// =============================================================================
// Constructors
// =============================================================================

LlmEngine::LlmEngine(const LlmConfig& config)
    : impl_(std::make_unique<Impl>()) {
    impl_->config = config;
    impl_->ensure_initialized();
}

LlmEngine::LlmEngine(const std::string& model, const std::string& api_base)
    : impl_(std::make_unique<Impl>()) {
    impl_->config.model = model;
    impl_->config.api_base = api_base;
    impl_->ensure_initialized();
}

LlmEngine::~LlmEngine() = default;

// =============================================================================
// Streaming generation
// =============================================================================

LlmResult LlmEngine::ChatStream(
    const std::vector<ChatMessage>& messages,
    LlmStreamCallback callback,
    const std::string& tools_json
) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    impl_->ensure_initialized();

    auto start = std::chrono::high_resolution_clock::now();

    auto params = impl_->build_params(tools_json);
    auto cr = impl_->backend->chat_stream(messages, params, callback);

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();

    LlmResult result;
    result.content = std::move(cr.content);
    result.tool_calls_json = std::move(cr.tool_calls_json);
    result.has_tool_calls = cr.has_tool_calls;
    result.cancelled = cr.cancelled;
    result.error = std::move(cr.error);
    result.latency_ms = ms;
    result.finish_reason = std::move(cr.finish_reason);
    result.prompt_tokens = cr.prompt_tokens;
    result.completion_tokens = cr.completion_tokens;
    result.total_tokens = cr.total_tokens;

    impl_->last_latency_ms.store(ms);
    impl_->total_inferences.fetch_add(1);

    return result;
}

LlmResult LlmEngine::GenerateStream(
    const std::string& prompt,
    LlmStreamCallback callback
) {
    std::vector<ChatMessage> messages;
    if (!impl_->config.system_prompt.empty()) {
        messages.push_back(ChatMessage::System(impl_->config.system_prompt));
    }
    messages.push_back(ChatMessage::User(prompt));
    return ChatStream(messages, callback);
}

// =============================================================================
// Synchronous generation
// =============================================================================

LlmResult LlmEngine::Chat(
    const std::vector<ChatMessage>& messages,
    const std::string& tools_json
) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    impl_->ensure_initialized();

    auto start = std::chrono::high_resolution_clock::now();

    auto params = impl_->build_params(tools_json);
    auto cr = impl_->backend->chat(messages, params);

    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();

    LlmResult result;
    result.content = std::move(cr.content);
    result.tool_calls_json = std::move(cr.tool_calls_json);
    result.has_tool_calls = cr.has_tool_calls;
    result.cancelled = cr.cancelled;
    result.error = std::move(cr.error);
    result.latency_ms = ms;
    result.finish_reason = std::move(cr.finish_reason);
    result.prompt_tokens = cr.prompt_tokens;
    result.completion_tokens = cr.completion_tokens;
    result.total_tokens = cr.total_tokens;

    impl_->last_latency_ms.store(ms);
    impl_->total_inferences.fetch_add(1);

    return result;
}

std::string LlmEngine::Generate(const std::string& prompt) {
    std::vector<ChatMessage> messages;
    if (!impl_->config.system_prompt.empty()) {
        messages.push_back(ChatMessage::System(impl_->config.system_prompt));
    }
    messages.push_back(ChatMessage::User(prompt));

    auto result = Chat(messages);
    if (!result.error.empty()) return "Error: " + result.error;
    return result.content;
}

// =============================================================================
// Dynamic configuration (thread-safe)
// =============================================================================

void LlmEngine::SetModel(const std::string& model) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    impl_->config.model = model;
    if (impl_->backend) impl_->backend->update_config("model", model);
}

void LlmEngine::SetSystemPrompt(const std::string& prompt) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    impl_->config.system_prompt = prompt;
}

void LlmEngine::SetMaxTokens(int max_tokens) {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    impl_->config.max_tokens = max_tokens;
}

LlmConfig LlmEngine::GetConfig() const {
    std::lock_guard<std::mutex> lock(impl_->mutex);
    return impl_->config;
}

bool LlmEngine::IsInitialized() const {
    return impl_->initialized;
}

} // namespace Evo
