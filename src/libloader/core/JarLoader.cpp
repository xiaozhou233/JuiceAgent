#include <Loader.hpp>
#include <jni.h>
#include <jvmti.h>
#include <string>

#include <JuiceAgent/Utils.hpp>
#include <JuiceAgent/Logger.hpp>
#include <JuiceAgent/JuiceAgent-API-1.5.0+build.1.hpp>

namespace {
    constexpr const char* LOAD_METHOD_SYSTEM = "AddToSystemClassLoaderSearch";
    constexpr const char* LOAD_METHOD_BOOTSTRAP = "AddToBootstrapClassLoaderSearch";

    // Registers jar_path with the class loader search path selected by load_method.
    //
    // Every jar (JuiceAgent-API itself and the injected jars) has to be registered
    // with the same class loader, otherwise Class.forName() on the Java side cannot
    // resolve the entry class. Callers normalise load_method first, so the fallback
    // below only guards against misuse of this helper.
    jvmtiError add_to_class_loader_search(jvmtiEnv* jvmti, const std::string& jar_path, const std::string& load_method) {
        if (load_method == LOAD_METHOD_BOOTSTRAP) {
            return jvmti->AddToBootstrapClassLoaderSearch(jar_path.c_str());
        }

        return jvmti->AddToSystemClassLoaderSearch(jar_path.c_str());
    }
}

std::string JuiceAgent::Loader::normalize_load_method(const std::string& load_method) {
    if (load_method == LOAD_METHOD_SYSTEM || load_method == LOAD_METHOD_BOOTSTRAP) {
        return load_method;
    }

    spdlog::warn("[PreLoad] Unknown LoadMethod: {} , use {}", load_method, LOAD_METHOD_SYSTEM);

    return LOAD_METHOD_SYSTEM;
}

bool JuiceAgent::Loader::load_builtin(jvmtiEnv* jvmti, const std::string& load_method) {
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
    const jvmtiError status = add_to_class_loader_search(jvmti, juiceagent_api_path, load_method);
    if (status != JVMTI_ERROR_NONE) {
        spdlog::error("Failed to add JuiceAgent API via {}! code: {}", load_method, static_cast<int>(status));
        return false;
    }

    spdlog::info("JuiceAgent API loaded via {}", load_method);

    return true;
}

bool JuiceAgent::Loader::load_custom(jvmtiEnv* jvmti, const char* jar_path, const std::string& load_method) {
    spdlog::info("Loading custom jar: {}", jar_path);

    const jvmtiError status = add_to_class_loader_search(jvmti, jar_path, load_method);
    if (status != JVMTI_ERROR_NONE) {
        spdlog::error("Failed to add custom jar via {}! code: {}", load_method, static_cast<int>(status));
        return false;
    }

    spdlog::info("Custom jar loaded via {}", load_method);

    return true;
}
