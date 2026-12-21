#include <Loader.hpp>
#include <jni.h>
#include <jvmti.h>
#include <string>

#include <JuiceAgent/Utils.hpp>
#include <JuiceAgent/Logger.hpp>
#include <JuiceAgent/JuiceAgent-Bridge-1.5.1.hpp>

namespace {
    constexpr const char* LOAD_METHOD_SYSTEM = "AddToSystemClassLoaderSearch";
    constexpr const char* LOAD_METHOD_BOOTSTRAP = "AddToBootstrapClassLoaderSearch";

    // Registers jar_path with the class loader search path selected by load_method.
    //
    // Every jar (JuiceAgent-Bridge itself and the injected jars) has to be registered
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

bool JuiceAgent::Loader::load_builtin(jvmtiEnv* jvmti, const std::string& load_method, std::string& bridge_jar_path) {
    // Extract JuiceAgent Bridge to temp file
    std::string hash =
        JuiceAgent::Resource::juiceagent_bridge_bytes_sha256;

    std::string file_name =
        hash.substr(0, 8) + "_" +
        JuiceAgent::Resource::juiceagent_bridge_bytes_name;

    std::string juiceagent_bridge_path =
        JuiceAgent::Utils::File::write_to_tempfile(
            JuiceAgent::Resource::juiceagent_bridge_bytes,
            JuiceAgent::Resource::juiceagent_bridge_bytes_len,
            file_name
        );

    if (juiceagent_bridge_path.empty()) {
        spdlog::error("Failed to write the embedded JuiceAgent Bridge jar to a temporary file!");
        return false;
    }

    // Debug
    spdlog::debug("JuiceAgent Bridge path: {}", juiceagent_bridge_path);
    spdlog::debug("JuiceAgent Bridge size: {}", JuiceAgent::Resource::juiceagent_bridge_bytes_len);
    spdlog::debug("JuiceAgent Bridge sha256: {}", JuiceAgent::Resource::juiceagent_bridge_bytes_sha256);

    // Load JuiceAgent Bridge
    const jvmtiError status = add_to_class_loader_search(jvmti, juiceagent_bridge_path, load_method);
    if (status != JVMTI_ERROR_NONE) {
        spdlog::error("Failed to add JuiceAgent Bridge via {}! code: {}", load_method, static_cast<int>(status));
        return false;
    }

    spdlog::info("JuiceAgent Bridge loaded via {}", load_method);
    bridge_jar_path = juiceagent_bridge_path;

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
