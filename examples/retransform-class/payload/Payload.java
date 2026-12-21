package demo;

import cn.xiaozhou233.juiceagent.bridge.JuiceAgent;

import java.io.ByteArrayOutputStream;
import java.io.InputStream;

public class Payload {
    public static void entry() throws Exception {
        System.out.println("[Payload] Loaded. Retransforming TargetApp...");

        byte[] bytes = readResource("/new_target.class");
        boolean ok = JuiceAgent.retransformClassByName("TargetApp", bytes, bytes.length);

        System.out.println("[Payload] retransformClassByName returned " + ok);
        if (!ok) {
            System.out.println("[Payload] TargetApp must be loaded already.");
        }
    }

    private static byte[] readResource(String name) throws Exception {
        try (InputStream in = Payload.class.getResourceAsStream(name)) {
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
