#include <string>
#include <JuiceAgent/Logger.hpp>
#include <JuiceAgent.hpp>
#include <JuiceAgent/Config.hpp>
#include <jni_common.hpp>
#include <services.hpp>
#include <eventbus.hpp>
#include <event/event_type.hpp>

namespace JuiceAgent {
    // Singleton
    Agent& Agent::getInstance() {
        static Agent instance;
        return instance;
    }

    bool Agent::preload(JavaVM* jvm, JNIEnv* env, jvmtiEnv* jvmti, const std::string& runtime_dir) {
        // Check if the agent is already loaded
        if(Agent::getInstance().isLoaded()) {
            spdlog::warn("[JuiceAgent] Agent already loaded! Loading again will cause problems!");
        }

        // Environment check
        if(!jvm) {
            spdlog::error("[JuiceAgent] No JVM found!");
            return false;
        }
        if(!env) {
            spdlog::error("[JuiceAgent] Could not get JNIEnv!");
            return false;
        }
        if(!jvmti) {
            spdlog::error("[JuiceAgent] Could not get JVMTI!");
            return false;
        }
        if(runtime_dir.empty()) {
            spdlog::warn("[JuiceAgent] No runtime directory specified!");
            spdlog::warn("[JuiceAgent] No config provided, Modules will not be loaded!");
        } else {
            JuiceAgent::Config::Config cfg(runtime_dir);
            setConfig(std::move(cfg));
            if(!getConfig().isValid()) {
                spdlog::warn("[JuiceAgent] Config is not valid!");
                spdlog::warn("[JuiceAgent] No config provided, Modules will not be loaded!");
            }
        }

        // Set Environment
        setJavaVM(jvm);
        setJNIEnv(env);
        setJVMTI(jvmti);
        // Debug
        spdlog::debug("[JuiceAgent] JavaVM: {:p}, JNIEnv: {:p}, JVMTI: {:p}",
              (void*)jvm,
              (void*)env,
              (void*)jvmti);
    
        setLoaded(true);

        // Post preload event (after environment is set so listeners
        // can access the agent state via Agent::getInstance())
        EventPreLoad preloadEvent{ jvm, env, jvmti };
        EventBus::getInstance().post(preloadEvent);

        return true;
    }

    bool Agent::init() {
        if(!isLoaded()) {
            spdlog::error("[JuiceAgent] Agent not loaded! Please call preload() first!");
            return false;
        }
        if(initialized_) {
            spdlog::warn("[JuiceAgent] Agent already initialized! Skipping...");
            return true;
        }

        // Add Abilities
        jvmtiCapabilities caps{};
        caps.can_get_bytecodes = 1;
        caps.can_redefine_classes = 1;
        caps.can_redefine_any_class = 1;
        caps.can_retransform_classes = 1;
        caps.can_retransform_any_class = 1;    
        caps.can_generate_all_class_hook_events = 1;
        jint result = getJVMTI()->AddCapabilities(&caps);
        if(result != JVMTI_ERROR_NONE) {
            spdlog::error("[JuiceAgent] Could not add JVMTI capabilities: {}", result);
            return false;
        }
        spdlog::info("[JuiceAgent] Added JVMTI capabilities");

        // Register callbacks
        jvmtiEventCallbacks callbacks{};
        callbacks.ClassFileLoadHook = &ClassFileLoadHook;
        result = getJVMTI()->SetEventCallbacks(&callbacks, sizeof(callbacks));
        if(result != JVMTI_ERROR_NONE) {
            spdlog::error("[JuiceAgent] Could not set JVMTI event callbacks: {}", result);
            return false;
        }

        // Enable events
        result = getJVMTI()->SetEventNotificationMode(JVMTI_ENABLE, JVMTI_EVENT_CLASS_FILE_LOAD_HOOK, nullptr);
        if(result != JVMTI_ERROR_NONE) {
            spdlog::error("[JuiceAgent] Could not enable JVMTI event notifications: {}", result);
            return false;
        }

        // Initialize services
        if(!JuiceAgent::Services::initializeAll()) {
            spdlog::error("[JuiceAgent] Failed to initialize services");
            return false;
        }

        // Only mark the agent ready once every step above succeeded, so a failed
        // init() can be retried instead of being reported as "already initialized".
        initialized_ = true;

        // Post loaded event
        EventLoaded loadedEvent{ getJavaVM(), getJNIEnv(), getJVMTI() };
        EventBus::getInstance().post(loadedEvent);

        return true;
    }
}