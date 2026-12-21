package demo;

import java.lang.management.ManagementFactory;

public class TargetApp {
    public static void main(String[] args) throws Exception {
        String pid = ManagementFactory.getRuntimeMXBean().getName().split("@")[0];
        System.out.println("[Target] I am the target JVM (PID: " + pid + ")");

        // Load demo.Sample before the injection so the payload can inspect it.
        Sample.say();

        while (true) {
            Thread.sleep(1000);
        }
    }
}
