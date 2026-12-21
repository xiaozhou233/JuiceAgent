#pragma once

#include <string>

#include <jvm/jni.h>
#include <jvm/jvmti.h>
#include <JuiceAgent/Config.hpp>

namespace JuiceAgent::Loader {
    void entrypoint(const char* runtime_dir);
    void preload(const char* runtime_dir, JNIEnv* env, jvmtiEnv* jvmti);
    void initialize(const char* runtime_dir, JNIEnv* env, jvmtiEnv* jvmti,
                    JuiceAgent::Config::Config& cfg, const std::string& bridge_jar_path);

    // Returns load_method if it is a known value, otherwise the default
    // (AddToSystemClassLoaderSearch) plus a warning.
    std::string normalize_load_method(const std::string& load_method);

    bool load_builtin(jvmtiEnv* jvmti, const std::string& load_method, std::string& bridge_jar_path);
    bool load_custom(jvmtiEnv* jvmti, const char* jar_path, const std::string& load_method);
} // namespace JuiceAgent::Loader
