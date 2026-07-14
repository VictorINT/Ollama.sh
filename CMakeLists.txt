cmake_minimum_required(VERSION 3.16)

project(how VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Dependencies ---

# libcurl: HTTP client for talking to the Ollama API
find_package(CURL REQUIRED)

# nlohmann/json: JSON parsing (downloaded automatically at configure time)
include(FetchContent)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(json)

# --- Sources ---

# For now only main.cpp exists; more .cpp files will be added step by step.
set(HOW_SOURCES
    src/main.cpp
    src/context.cpp
    src/ollama_client.cpp
    src/prompt.cpp
    src/parser.cpp
    src/executor.cpp
    src/setup_fish.cpp
)

# --- Target ---

add_executable(how ${HOW_SOURCES})

target_include_directories(how
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(how
    PRIVATE
        CURL::libcurl
        nlohmann_json::nlohmann_json
)

# --- Install ---

install(TARGETS how RUNTIME DESTINATION bin)
