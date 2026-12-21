import java.lang.management.ManagementFactory;

public class TargetApp {
    public static void say() {
        System.out.println("[Target] Hello from the original TargetApp.");
        System.out.println("[Target] This line was added by retransform!");
    }

    public static void main(String[] args) throws Exception {
        String pid = ManagementFactory.getRuntimeMXBean().getName().split("@")[0];
        System.out.println("[Target] I am the target JVM (PID: " + pid + ")");
        while (true) {
            say();
            Thread.sleep(1000);
        }
    }
}
