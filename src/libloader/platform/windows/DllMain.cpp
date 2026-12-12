#include <windows.h>

#include <filesystem>
#include <string>

#include "JuiceAgent/Logger.hpp"
#include "Loader.hpp"


BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
    switch (fdwReason) {
        case DLL_PROCESS_ATTACH: {
            const char* runtime_dir = (const char*)lpReserved;

            // Keep the log next to the runtime config instead of dropping it in
            // the target process' working directory.
            std::string log_path = "libloader.log";
            if (runtime_dir && runtime_dir[0] != '\0') {
                log_path = (std::filesystem::path(runtime_dir) / "libloader.log").string();
            }

            Logger::init(log_path);
            spdlog::info("DllMain: DLL_PROCESS_ATTACH, runtime_dir: {}", runtime_dir ? runtime_dir : "NULL");

            JuiceAgent::Loader::entrypoint(runtime_dir);
            break;
        }

        case DLL_PROCESS_DETACH: {
            spdlog::info("DllMain: DLL_PROCESS_DETACH");
            break;
        }
    }
    return TRUE;
}
