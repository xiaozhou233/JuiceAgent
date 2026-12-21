import cn.xiaozhou233.juiceagent.bridge.JuiceAgent;

public class payload {
    public static void entry() throws java.io.IOException {
        System.out.println("Payload loaded!");
        
        java.io.InputStream in = new java.io.FileInputStream("new_target.class");
        java.io.ByteArrayOutputStream out = new java.io.ByteArrayOutputStream();
        byte[] buf = new byte[4096];
        int len;
        while ((len = in.read(buf)) != -1) {
            out.write(buf, 0, len);
        }
        byte[] bytes = out.toByteArray();
        in.close();

        JuiceAgent.retransformClassByName(
                "target",
                bytes,
                bytes.length
        );

        System.out.println("Payload executed!");
    }
}