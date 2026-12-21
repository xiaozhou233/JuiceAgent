package cn.xiaozhou233.juiceagent.injector;

/**
 * Minimal JNI binding for libinject.dll.
 * Matches the native symbols exported by src/libinject/libinject.c.
 */
public final class Injector {
    private Injector() {}

    public static native boolean inject(int pid, String libLoaderPath);

    public static native boolean inject(int pid, String libLoaderPath, String configDir);
}
