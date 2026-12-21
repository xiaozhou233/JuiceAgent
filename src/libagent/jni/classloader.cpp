#include <jni_common.hpp>

// Add jar to bootstrap classloader search path
JNIEXPORT jboolean JNICALL Java_cn_xiaozhou233_juiceagent_bridge_JuiceAgent_addToBootstrapClassLoaderSearch
  (JNIEnv *env, jclass, jstring jar_path) {
    auto& agent = JuiceAgent::Agent::getInstance();
    
    if (!check_env(agent)) 
      return JNI_FALSE;

    const char* j_jar_path = env->GetStringUTFChars(jar_path, nullptr);
    if (!j_jar_path) {
        spdlog::error("Path is NULL!");
        return JNI_FALSE;
    }

    jvmtiError result = agent.getJVMTI()->AddToBootstrapClassLoaderSearch(j_jar_path);
    if (result != JVMTI_ERROR_NONE) {
        spdlog::error("Cannot AddToBootstrapClassLoaderSearch [result={}]", static_cast<int>(result));
        env->ReleaseStringUTFChars(jar_path, j_jar_path);
        return JNI_FALSE;
    }
    spdlog::info("AddToBootstrapClassLoaderSearch: {}", j_jar_path);

    env->ReleaseStringUTFChars(jar_path, j_jar_path);
    return JNI_TRUE;
}

// Add jar to system classloader search path
JNIEXPORT jboolean JNICALL Java_cn_xiaozhou233_juiceagent_bridge_JuiceAgent_addToSystemClassLoaderSearch
  (JNIEnv *env, jclass, jstring jar_path) {
    auto& agent = JuiceAgent::Agent::getInstance();
    if (!check_env(agent)) 
      return JNI_FALSE;

    const char* j_jar_path = env->GetStringUTFChars(jar_path, nullptr);
    if (!j_jar_path) {
        spdlog::error("Path is NULL!");
        return JNI_FALSE;
    }

    jvmtiError result = agent.getJVMTI()->AddToSystemClassLoaderSearch(j_jar_path);
    if (result != JVMTI_ERROR_NONE) {
        spdlog::error("Cannot AddToSystemClassLoaderSearch [result={}]", static_cast<int>(result));
        env->ReleaseStringUTFChars(jar_path, j_jar_path);
        return JNI_FALSE;
    }
    spdlog::info("AddToSystemClassLoaderSearch: {}", j_jar_path);

    env->ReleaseStringUTFChars(jar_path, j_jar_path);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL Java_cn_xiaozhou233_juiceagent_bridge_JuiceAgent_addToClassLoader
  (JNIEnv *env, jclass, jstring jar_path, jobject target_classloader) {

    auto& agent = JuiceAgent::Agent::getInstance();

    if (!check_env(agent))
        return JNI_FALSE;

    if (!jar_path || !target_classloader)
        return JNI_FALSE;

    // All references created below (Class/File/URI/URL) are released together,
    // so the many error paths below cannot leak local refs on a long-lived
    // agent thread.
    if (env->PushLocalFrame(16) < 0) {
        env->ExceptionClear();
        return JNI_FALSE;
    }

    // --- Try URLClassLoader path ---
    // Local references created in this block are released by the single
    // PopLocalFrame below (success or fallback); do not delete them by hand to
    // avoid double-deletes.
    jclass urlClassLoader = env->FindClass("java/net/URLClassLoader");
    if (env->ExceptionCheck() || !urlClassLoader) {
        env->ExceptionClear();
        goto FALLBACK;
    }

    if (env->IsInstanceOf(target_classloader, urlClassLoader)) {

        jclass fileClass = env->FindClass("java/io/File");
        if (env->ExceptionCheck() || !fileClass) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jmethodID fileInit = env->GetMethodID(fileClass, "<init>", "(Ljava/lang/String;)V");
        if (env->ExceptionCheck() || !fileInit) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jobject file = env->NewObject(fileClass, fileInit, jar_path);
        if (env->ExceptionCheck() || !file) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jmethodID toURI = env->GetMethodID(fileClass, "toURI", "()Ljava/net/URI;");
        if (env->ExceptionCheck() || !toURI) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jobject uri = env->CallObjectMethod(file, toURI);
        if (env->ExceptionCheck() || !uri) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jclass uriClass = env->FindClass("java/net/URI");
        if (env->ExceptionCheck() || !uriClass) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jmethodID toURL = env->GetMethodID(uriClass, "toURL", "()Ljava/net/URL;");
        if (env->ExceptionCheck() || !toURL) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jobject url = env->CallObjectMethod(uri, toURL);
        if (env->ExceptionCheck() || !url) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        jmethodID addURL = env->GetMethodID(urlClassLoader, "addURL", "(Ljava/net/URL;)V");
        if (env->ExceptionCheck() || !addURL) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        env->CallVoidMethod(target_classloader, addURL, url);
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            goto FALLBACK;
        }

        env->PopLocalFrame(nullptr);
        return JNI_TRUE;
    }

FALLBACK:

    // Release every reference created in the URLClassLoader attempt.
    env->PopLocalFrame(nullptr);

    // --- JVMTI fallback ---
    // A plain ClassLoader is not a URLClassLoader. As before, append the jar to
    // the system class loader search path (this is the documented behaviour and
    // is exercised by the AddToClassLoader test).
    spdlog::debug("addToClassLoader: target is not a URLClassLoader, falling back to the system class loader");
    const char* j_jar_path = env->GetStringUTFChars(jar_path, nullptr);
    if (!j_jar_path)
        return JNI_FALSE;

    jvmtiError err = agent.getJVMTI()->AddToSystemClassLoaderSearch(j_jar_path);

    env->ReleaseStringUTFChars(jar_path, j_jar_path);

    if (err != JVMTI_ERROR_NONE) {
        return JNI_FALSE;
    }

    return JNI_TRUE;
}

// TODO: Safety and Compatibility: Define Class
// Define class using target classloader
JNIEXPORT jclass JNICALL Java_cn_xiaozhou233_juiceagent_bridge_JuiceAgent_defineClass
  (JNIEnv *env, jclass, jobject target_classloader, jbyteArray bytes) {
    auto& agent = JuiceAgent::Agent::getInstance();

    if (!check_env(agent))
        return nullptr;

    if (!target_classloader || !bytes) {
        spdlog::error("[defineClass] class loader or byte array is null");
        return nullptr;
    }

    jclass clClass = env->FindClass("java/lang/ClassLoader");
    if (!clClass) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        spdlog::error("[defineClass] Failed to find java/lang/ClassLoader");
        return nullptr;
    }

    jmethodID defineClass = env->GetMethodID(clClass, "defineClass", "([BII)Ljava/lang/Class;");
    if (!defineClass) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(clClass);
        spdlog::error("[defineClass] Failed to resolve ClassLoader.defineClass");
        return nullptr;
    }

    const jsize length = env->GetArrayLength(bytes);
    jobject classDefined = env->CallObjectMethod(target_classloader, defineClass, bytes, 0, length);
    env->DeleteLocalRef(clClass);

    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
        return nullptr;
    }

    return static_cast<jclass>(classDefined);
}

JNIEXPORT jobjectArray JNICALL Java_cn_xiaozhou233_juiceagent_bridge_JuiceAgent_getLoadedClasses
  (JNIEnv *env, jclass) {
    auto& agent = JuiceAgent::Agent::getInstance();

    if (!check_env(agent))
        return nullptr;

    jint count = 0;
    jclass* classes = nullptr;
    jvmtiError err = agent.getJVMTI()->GetLoadedClasses(&count, &classes);
    if (err != JVMTI_ERROR_NONE) {
        spdlog::error("GetLoadedClasses failed: {}", static_cast<int>(err));
        return nullptr;
    }

    jclass classClass = env->FindClass("java/lang/Class");
    if (!classClass) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        agent.getJVMTI()->Deallocate((unsigned char*)classes);
        spdlog::error("GetLoadedClasses: failed to find java/lang/Class");
        return nullptr;
    }

    jobjectArray classesArray = env->NewObjectArray(count, classClass, nullptr);
    env->DeleteLocalRef(classClass);
    if (!classesArray) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        agent.getJVMTI()->Deallocate((unsigned char*)classes);
        return nullptr;
    }

    for (jint i = 0; i < count; i++) {
        if (!env->ExceptionCheck()) {
            env->SetObjectArrayElement(classesArray, i, classes[i]);
        }
        // JVMTI returns local references; drop each one as we go so a process
        // with tens of thousands of loaded classes cannot exhaust the local
        // reference table.
        env->DeleteLocalRef(classes[i]);
    }

    agent.getJVMTI()->Deallocate((unsigned char*)classes);

    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        env->DeleteLocalRef(classesArray);
        return nullptr;
    }

    return classesArray;
}

JNIEXPORT jclass JNICALL Java_cn_xiaozhou233_juiceagent_bridge_JuiceAgent_getClassByName
(JNIEnv *env, jclass, jstring name) {
    auto& agent = JuiceAgent::Agent::getInstance();

    if (!check_env(agent))
        return nullptr;

    const char* utf = env->GetStringUTFChars(name, nullptr);
    if (!utf) {
        spdlog::error("Class name is NULL!");
        return nullptr;
    }

    // Convert Java name to internal name: a.b.C -> a/b/C
    std::string internal_name(utf);
    std::replace(internal_name.begin(), internal_name.end(), '.', '/');
    env->ReleaseStringUTFChars(name, utf);

    // Get all loaded classes
    jint count = 0;
    jclass* classes = nullptr;
    if (agent.getJVMTI()->GetLoadedClasses(&count, &classes) != JVMTI_ERROR_NONE || count == 0) {
        spdlog::error("GetLoadedClasses failed or no classes loaded");
        return nullptr;
    }

    jclass result = nullptr;

    for (jint i = 0; i < count; i++) {
        char* signature = nullptr;
        if (agent.getJVMTI()->GetClassSignature(classes[i], &signature, nullptr) != JVMTI_ERROR_NONE || !signature)
            continue;

        size_t sig_len = strlen(signature);
        if (sig_len > 2 && signature[0] == 'L' && signature[sig_len - 1] == ';' &&
            internal_name.size() == sig_len - 2 &&
            strncmp(signature + 1, internal_name.c_str(), sig_len - 2) == 0) {
            result = static_cast<jclass>(env->NewLocalRef(classes[i]));
            agent.getJVMTI()->Deallocate((unsigned char*)signature);
            break;
        }

        agent.getJVMTI()->Deallocate((unsigned char*)signature);
    }

    if (classes) {
        agent.getJVMTI()->Deallocate((unsigned char*)classes);
    }

    if (!result) {
        spdlog::error("Failed to find loaded class: {}", internal_name);
    }

    return result;
}