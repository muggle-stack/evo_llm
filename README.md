# LLM - 大语言模型客户端

Ollama / OpenAI 兼容 API 的 C++ 客户端，支持流式/同步聊天、工具调用（Tool Calling）和 Ollama 模型管理。

## 特性

- 兼容 OpenAI Chat Completions API，可对接 Ollama、vLLM、OpenAI 等服务
- 流式生成（SSE）与同步生成两种模式
- 工具调用（Function Calling / Tool Calling）支持
- Ollama 管理 API：拉取模型、列出模型、版本查询
- Builder 风格链式配置
- PIMPL 模式，线程安全

## 依赖

### 系统依赖

| 平台 | 安装命令 |
|------|---------|
| Ubuntu/Debian | `sudo apt install libcurl4-openssl-dev` |
| macOS | `brew install curl` |

nlohmann/json v3.11.3 由 CMake FetchContent 自动下载。

本地 LLM 推荐安装 [Ollama](https://ollama.com/)：`ollama pull qwen2.5:0.5b`

## 编译

```bash
mkdir -p build && cd build
cmake .. && make -j$(nproc 2>/dev/null || sysctl -n hw.ncpu)
```

编译产物：

```
build/lib/libllm.a    # LLM 客户端静态库
```

## 快速开始

### C++

**Ollama 本地推理：**

```cpp
#include "llm_api.hpp"

int main() {
    auto config = Evo::LlmConfig::Ollama("qwen2.5:0.5b");
    Evo::LlmEngine engine(config);

    std::string reply = engine.Generate("你好，请介绍一下自己");
    std::cout << reply << std::endl;
    return 0;
}
```

**云端 API：**

```cpp
auto config = Evo::LlmConfig::CloudAPI(
    "https://api.openai.com/v1", "sk-xxx", "gpt-4o");
Evo::LlmEngine engine(config);
```

**流式聊天：**

```cpp
std::vector<Evo::ChatMessage> messages = {
    Evo::ChatMessage::System("你是一个有用的助手"),
    Evo::ChatMessage::User("什么是量子计算？")
};

auto result = engine.ChatStream(messages, [](const std::string& chunk, bool done, const std::string& err) {
    if (!err.empty()) { std::cerr << err; return false; }
    std::cout << chunk << std::flush;
    return true;  // 返回 false 可取消
});
```

**工具调用：**

```cpp
std::string tools_json = R"([{
    "type": "function",
    "function": {
        "name": "get_weather",
        "description": "获取天气信息",
        "parameters": { "type": "object", "properties": { "city": { "type": "string" } } }
    }
}])";

auto result = engine.Chat(messages, tools_json);
if (result.HasToolCalls()) {
    // result.tool_calls_json 包含调用信息
    // 构造 Tool 消息返回结果
    messages.push_back(Evo::ChatMessage::Assistant(result.content, result.tool_calls_json));
    messages.push_back(Evo::ChatMessage::Tool("晴天，25°C", tool_call_id));
}
```

## API 概览

### 核心类（命名空间 `Evo::`）

| 类/结构体 | 说明 |
|-----------|------|
| `LlmEngine` | LLM 推理引擎，线程安全 |
| `LlmConfig` | 引擎配置，提供 `Ollama()`/`CloudAPI()` 工厂方法 |
| `ChatMessage` | 聊天消息，提供 `System()`/`User()`/`Assistant()`/`Tool()` 工厂方法 |
| `LlmResult` | 推理结果，含文本内容、工具调用、延迟指标 |
| `LlmStreamCallback` | 流式回调函数类型，返回 `false` 可取消生成 |

### 关键方法

| 方法 | 说明 |
|------|------|
| `Generate(prompt)` | 简单文本生成（同步） |
| `Chat(messages, tools_json)` | 聊天补全（同步），可选工具定义 |
| `GenerateStream(prompt, callback)` | 流式文本生成 |
| `ChatStream(messages, callback, tools_json)` | 流式聊天补全，可选工具调用 |
| `IsAvailable()` | 检查 Ollama 服务是否可用 |
| `ListModels()` | 列出 Ollama 已有模型 |
| `PullModel(name)` | 拉取 Ollama 模型 |

## 配置参数

### LlmConfig

| 参数 | 类型 | 默认值 | 说明 |
|------|------|--------|------|
| `api_base` | `string` | `"http://localhost:11434/v1"` | API 基础 URL |
| `api_key` | `string` | `""` | API 密钥（Ollama 不需要） |
| `model` | `string` | `"qwen2.5:0.5b"` | 模型名称 |
| `system_prompt` | `string` | `""` | 系统提示词 |
| `max_tokens` | `int` | `512` | 最大输出 token 数 |
| `temperature` | `float` | `0.7` | 采样温度 |
| `connect_timeout_s` | `int` | `30` | 连接超时（秒） |
| `request_timeout_s` | `int` | `300` | 请求超时（秒） |

## CMake 集成

```cmake
add_subdirectory(modules/llm)
target_link_libraries(your_target PRIVATE llm)
```

## 许可证

MIT License - 详见 [LICENSE](LICENSE)
