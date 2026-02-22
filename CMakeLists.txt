cmake_minimum_required(VERSION 3.16)
project(llm VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Dependencies
find_package(CURL REQUIRED)

# nlohmann/json via FetchContent (same version as mcp module)
include(FetchContent)
FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
FetchContent_MakeAvailable(json)

# Sources
set(LLM_SOURCES
    src/llm_engine.cpp
    src/ollama_utils.cpp
    src/backends/openai_backend.cpp
)

# Static library (consistent with stt/tts/vad)
add_library(llm STATIC ${LLM_SOURCES})

target_include_directories(llm PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/inc
)

target_include_directories(llm PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_definitions(llm PRIVATE USE_HTTP_CLIENT)

target_link_libraries(llm
    PUBLIC CURL::libcurl
    PRIVATE nlohmann_json::nlohmann_json
    PRIVATE pthread
)

set_target_properties(llm PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib
)

if(NOT MSVC)
    target_compile_options(llm PRIVATE -Wall -Wextra)
endif()
