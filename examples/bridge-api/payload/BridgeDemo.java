package demo;

import cn.xiaozhou233.juiceagent.bridge.JuiceAgent;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.InputStream;
import java.lang.reflect.Method;

public class BridgeDemo {
    public static void run() throws Exception {
        System.out.println("[Bridge] ---- loaded classes and lookups ----");

        Class<?>[] loaded = JuiceAgent.getLoadedClasses();
        System.out.println("[Bridge] getLoadedClasses(): "
                + (loaded == null ? "null" : loaded.length + " classes"));

        Class<?> sample = JuiceAgent.getClassByName("demo.Sample");
        System.out.println("[Bridge] getClassByName(demo.Sample): " + sample);
        if (sample != null) {
            invokeStatic(sample, "say");
        }

        byte[] sampleBytes = JuiceAgent.getClassBytesByName("demo.Sample");
        System.out.println("[Bridge] getClassBytesByName(demo.Sample): " + describe(sampleBytes));

        System.out.println("[Bridge] ---- addToSystemClassLoaderSearch ----");
        File pluginJar = new File("plugin.jar").getAbsoluteFile();
        boolean added = JuiceAgent.addToSystemClassLoaderSearch(pluginJar.getPath());
        System.out.println("[Bridge] addToSystemClassLoaderSearch(plugin.jar): " + added);
        if (added) {
            invokeStatic(Class.forName("plugin.Plugin"), "hello");
        }

        System.out.println("[Bridge] ---- defineClass ----");
        byte[] generatedBytes = readResource("/generated/Generated.class");
        ClassLoader loader = new ClassLoader() {};
        Class<?> generated = JuiceAgent.defineClass(loader, generatedBytes);
        System.out.println("[Bridge] defineClass(generated.Generated): " + generated
                + ", defined in custom loader: "
                + (generated != null && generated.getClassLoader() == loader));
        if (generated != null) {
            invokeStatic(generated, "hello");
        }
    }

    private static void invokeStatic(Class<?> clazz, String method) throws Exception {
        Method m = clazz.getMethod(method);
        m.invoke(null);
    }

    private static String describe(byte[] bytes) {
        if (bytes == null) {
            return "null";
        }
        boolean magic = bytes.length >= 4
                && (bytes[0] & 0xFF) == 0xCA
                && (bytes[1] & 0xFF) == 0xFE
                && (bytes[2] & 0xFF) == 0xBA
                && (bytes[3] & 0xFF) == 0xBE;
        return bytes.length + " bytes (" + (magic ? "valid class file" : "unexpected header") + ")";
    }

    private static byte[] readResource(String name) throws Exception {
        try (InputStream in = BridgeDemo.class.getResourceAsStream(name)) {
            if (in == null) {
                throw new IllegalStateException("Missing resource: " + name);
            }
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            byte[] buf = new byte[4096];
            int len;
            while ((len = in.read(buf)) != -1) {
                out.write(buf, 0, len);
            }
            return out.toByteArray();
        }
    }
}
