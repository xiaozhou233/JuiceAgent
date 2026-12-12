#include "JuiceAgent/Logger.hpp"
#include "Loader.hpp"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#include <thread>

namespace fs = std::filesystem;

// Resolve the runtime/config directory shared with libloader:
// $JuiceAgent_ConfigPath, or $HOME/.juiceagent as a fallback.
static std::string resolve_config_dir() {
    const char* env = std::getenv("JuiceAgent_ConfigPath");
    if (env != nullptr && env[0] != '\0') {
        return env;
    }

    spdlog::trace("[libloader] JuiceAgent_ConfigPath is not set");

    const char* home = std::getenv("HOME");
    if (home == nullptr || home[0] == '\0') {
        spdlog::error("[libloader] HOME environment variable is not set");
        return {};
    }

    fs::path config_dir = fs::path(home) / ".juiceagent";

    std::error_code ec;
    fs::create_directories(config_dir, ec);
    if (ec) {
        spdlog::error("[libloader] Failed to create config directory: {}", ec.message());
        return {};
    }

    return config_dir.string();
}

static void run_loader() {
    const std::string current_path = resolve_config_dir();
    if (current_path.empty()) {
        return;
    }

    spdlog::info("[libloader] current path: {}", current_path);

    JuiceAgent::Loader::entrypoint(current_path.c_str());
}

__attribute__((constructor))
static void entry() {
    // Log under the config directory; an empty name selects the null sink so a
    // missing HOME never writes into the target process' working directory.
    const std::string config_dir = resolve_config_dir();
    const std::string log_path = config_dir.empty()
        ? std::string()
        : (fs::path(config_dir) / "libloader.log").string();

    Logger::init(log_path);

    spdlog::info("[libloader] loaded!");

    std::thread([] {
        run_loader();
    }).detach();
}
