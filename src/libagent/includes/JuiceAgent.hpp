#pragma once
#include <string>
#include <utility>

#include <jvm/jni.h>
#include <jvm/jvmti.h>
#include <JuiceAgent/Config.hpp>

namespace JuiceAgent {
    class Agent{
        private:
            JavaVM* jvm = nullptr;
            jvmtiEnv* jvmti = nullptr;
            // A JNIEnv is only valid on the thread that created it. Services that
            // run on another thread must attach with JavaVM::AttachCurrentThread
            // instead of reusing this pointer.
            JNIEnv* env = nullptr;
            JuiceAgent::Config::Config config;

            bool loaded = false;
            bool initialized_ = false;
        public:
            // Singleton
            static Agent& getInstance();

            Agent& operator=(const Agent&) = delete;

            // preload
            bool preload(JavaVM* jvm, JNIEnv* env, jvmtiEnv* jvmti, const std::string& runtime_dir);
            // init
            bool init();

            // getters
            JavaVM* getJavaVM() const { return jvm; }
            jvmtiEnv* getJVMTI() const { return jvmti; }
            JNIEnv* getJNIEnv() const { return env; }
            bool isLoaded() const { return loaded; }
            JuiceAgent::Config::Config& getConfig() { return config; }

            // setters
            void setJavaVM(JavaVM* jvm) { this->jvm = jvm; }
            void setJVMTI(jvmtiEnv* jvmti) { this->jvmti = jvmti; }
            void setJNIEnv(JNIEnv* env) { this->env = env; }
            void setLoaded(bool loaded) { this->loaded = loaded; }
            void setConfig(JuiceAgent::Config::Config config) { this->config = std::move(config); }
    };
}
