#include <Loader.hpp>
#include <jni.h>
#include <jvmti.h>
#include <string>

#include <JuiceAgent/Utils.hpp>
#include <JuiceAgent/Logger.hpp>
#include <JuiceAgent/JuiceAgent-API-1.4.1+build.1.hpp>

bool JuiceAgent::Loader::load_builtin(jvmtiEnv* jvmti, std::string load_method) {
    // Extract JuiceAgent API to temp file
    std::string hash =
        JuiceAgent::Resource::juiceagent_api_bytes_sha256;

    std::string file_name =
        hash.substr(0, 8) + "_" +
        JuiceAgent::Resource::juiceagent_api_bytes_name;

    std::string juiceagent_api_path =
        JuiceAgent::Utils::File::write_to_tempfile(
            JuiceAgent::Resource::juiceagent_api_bytes,
            JuiceAgent::Resource::juiceagent_api_bytes_len,
            file_name
        );

    if (juiceagent_api_path.empty()) {
        spdlog::error("Failed to write the embedded JuiceAgent API jar to a temporary file!");
        return false;
    }

    // Debug
    spdlog::debug("JuiceAgent API path: {}", juiceagent_api_path);
    spdlog::debug("JuiceAgent API size: {}", JuiceAgent::Resource::juiceagent_api_bytes_len);
    spdlog::debug("JuiceAgent API sha256: {}", JuiceAgent::Resource::juiceagent_api_bytes_sha256);

    // Load JuiceAgent API
    jvmtiError status;
    if (load_method == "AddToSystemClassLoaderSearch")
    {
        status = jvmti->AddToSystemClassLoaderSearch(juiceagent_api_path.c_str());
    } else if (load_method == "AddToBootstrapClassLoaderSearch")
    {
        status = jvmti->AddToBootstrapClassLoaderSearch(juiceagent_api_path.c_str());
    } else
    {
        spdlog::warn("[JarLoader] Unknown method: {} , Use AddToSystemClassLoaderSearch", load_method);
        status = jvmti->AddToSystemClassLoaderSearch(juiceagent_api_path.c_str());
    }
    if (status != JVMTI_ERROR_NONE) {
        spdlog::error("Failed to add JuiceAgent API to system classloader! code: {}", static_cast<int>(status));
        return false;
    }

    spdlog::info("JuiceAgent API loaded to system classloader!");

    return true;
}

bool JuiceAgent::Loader::load_custom(jvmtiEnv* jvmti, const char* jar_path, std::string load_method) {
    spdlog::info("Loading custom jar: {}", jar_path);

    jvmtiError status;
    if (load_method == "AddToSystemClassLoaderSearch")
    {
        status = jvmti->AddToSystemClassLoaderSearch(jar_path);
    } else if (load_method == "AddToBootstrapClassLoaderSearch")
    {
        status = jvmti->AddToBootstrapClassLoaderSearch(jar_path);
    } else
    {
        spdlog::warn("[JarLoader] Unknown method: {} , Use AddToSystemClassLoaderSearch", load_method);
        status = jvmti->AddToSystemClassLoaderSearch(jar_path);
    }
    if (status != JVMTI_ERROR_NONE) {
        spdlog::error("Failed to add custom jar to system classloader! code: {}", static_cast<int>(status));
        return false;
    }

    spdlog::info("Custom jar loaded to system classloader!");

    return true;
}
