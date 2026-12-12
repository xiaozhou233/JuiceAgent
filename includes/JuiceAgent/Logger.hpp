#pragma once

#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/null_sink.h>

namespace Logger {

// Check that `path` can actually be opened for writing before constructing an
// spdlog file sink. On failure spdlog either throws (libagent) or, because
// libloader is built with SPDLOG_NO_EXCEPTIONS, calls std::abort() - and an
// abort would take down the target process.
inline bool is_writable(const std::string& path) {
    std::ofstream probe(path, std::ios::binary | std::ios::app);
    return static_cast<bool>(probe);
}

inline void init(
    const std::string& file_name = "app.log",
    spdlog::level::level_enum level = spdlog::level::info
) {
    static bool initialized = false;

    if (initialized) {
        spdlog::warn("Logger already initialized, skipping");
        return;
    }

    std::vector<spdlog::sink_ptr> sinks;
    sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());

    // A relative file name would end up in the target process' working
    // directory; callers pass an absolute path (usually under the runtime dir).
    if (!file_name.empty() && is_writable(file_name)) {
        sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>(
            file_name,
            true
        ));
    } else {
        // Never abort the target process because a log file could not be
        // created: fall back to a null sink and keep the console output.
        sinks.push_back(std::make_shared<spdlog::sinks::null_sink_mt>());
    }

    auto logger = std::make_shared<spdlog::logger>(
        "app",
        sinks.begin(),
        sinks.end()
    );

    logger->set_level(level);
    logger->set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] %v");

    spdlog::set_default_logger(logger);

    // Flushing every trace/info line is expensive on the ClassFileLoadHook hot
    // path; flush warnings and errors immediately instead.
    spdlog::flush_on(spdlog::level::warn);

    initialized = true;
}

}
