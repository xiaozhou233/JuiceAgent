#include <windows.h>

#include "JuiceAgent/Logger.hpp"
#include "Loader.hpp"
#include <Loader.hpp>
#include <JvmAttach.hpp>
#include <JuiceAgent/Logger.hpp>
#include <atomic>
#include <jvm/jni.h>
#include <jvm/jvmti.h>
#include "MinHook.h"

using glClear_t = void (JNICALL*)(
    JNIEnv* env,
    jclass clazz,
    jint mask
);

glClear_t o_glClear = nullptr;


std::atomic<bool> g_hooked{false};

const char* g_path = nullptr;
JNIEnv* g_env = nullptr;
JavaVM* g_jvm = nullptr;
jvmtiEnv* g_jvmti = nullptr;

void JNICALL glClear_hook(
    JNIEnv* env,
    jclass clazz,
    jint mask
) {
    bool expected = false;

    if (g_hooked.compare_exchange_strong(expected, true)) {

        spdlog::info("[Hook] Initializing JNI");

        g_env = env;

        // Find String class
        jclass string_class = env->FindClass("java/lang/String");

        if (!string_class) {
            spdlog::error("[Hook] Failed to find String class");

            if (env->ExceptionCheck()) {
                env->ExceptionDescribe();
                env->ExceptionClear();
            }
        } else {
            spdlog::info("[Hook] Found String class");
            env->DeleteLocalRef(string_class);
        }

        // Get JVM
        spdlog::info("[Hook] Getting JVM");

        jint result = env->GetJavaVM(&g_jvm);

        if (result != JNI_OK || !g_jvm) {
            spdlog::error("[Hook] Failed to get JVM: {}", result);
            g_hooked.store(false);
            o_glClear(env, clazz, mask);
            return;
        }

        spdlog::info("[Hook] JVM: {}", (void*)g_jvm);

        // Get JVMTI
        spdlog::info("[Hook] Getting JVMTI");

        result = g_jvm->GetEnv(
            reinterpret_cast<void**>(&g_jvmti),
            JVMTI_VERSION_1_2
        );

        if (result != JNI_OK || !g_jvmti) {
            spdlog::error("[Hook] Failed to get JVMTI: {}", result);
        } else {
            spdlog::info("[Hook] JVMTI: {}", (void*)g_jvmti);
        }

        JuiceAgent::Loader::preload(g_path, g_env, g_jvmti);
    }

    o_glClear(env, clazz, mask);
}

int HookMinecraft() {
    spdlog::info("[Hook] Thread started");

    HMODULE lwjgl_opengl = nullptr;

    while (!(lwjgl_opengl = GetModuleHandleA("lwjgl_opengl.dll"))) {
        Sleep(100);
    }

    spdlog::info("[Hook] Module: {}", (void*)lwjgl_opengl);

    FARPROC proc = GetProcAddress(
        lwjgl_opengl,
        "Java_org_lwjgl_opengl_GL11C_glClear"
    );

    spdlog::info("[Hook] GetProcAddress returned: {}", (void*)proc);

    if (!proc) {
        spdlog::error("[Hook] glClear not found, error: {}", GetLastError());
        return 1;
    }

    LPVOID target = reinterpret_cast<LPVOID>(proc);

    spdlog::info("[Hook] Initializing MinHook");

    MH_STATUS status = MH_Initialize();

    spdlog::info("[Hook] MH_Initialize: {}", static_cast<int>(status));

    if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED) {
        return 1;
    }

    spdlog::info("[Hook] Creating hook");

    status = MH_CreateHook(
        target,
        reinterpret_cast<LPVOID>(&glClear_hook),
        reinterpret_cast<LPVOID*>(&o_glClear)
    );

    spdlog::info(
        "[Hook] MH_CreateHook: {}, original: {}",
        static_cast<int>(status),
        (void*)o_glClear
    );

    if (status != MH_OK) {
        return 1;
    }

    spdlog::info("[Hook] Enabling hook");

    status = MH_EnableHook(target);

    spdlog::info("[Hook] MH_EnableHook: {}", static_cast<int>(status));

    if (status != MH_OK) {
        return 1;
    }

    spdlog::info("[Hook] Successfully installed");

    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpReserved) {
    switch (fdwReason) {
        case DLL_PROCESS_ATTACH: {
            Logger::init("libloader.log");

            const char* runtime_dir = (const char*)lpReserved;
            spdlog::info("DllMain: DLL_PROCESS_ATTACH, runtime_dir: {}", runtime_dir ? runtime_dir : "NULL");

            g_path = runtime_dir;
            HookMinecraft();
            break;
        }

        case DLL_PROCESS_DETACH: {
            spdlog::info("DllMain: DLL_PROCESS_DETACH");
            break;
        }
    }
    return TRUE;
}
