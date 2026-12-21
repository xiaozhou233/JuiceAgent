import cn.xiaozhou233.juiceagent.injector.Injector;

import java.io.File;
import java.util.Scanner;

public class InjectJava {
    public static void main(String[] args) {
        System.load(new File("libinject.dll").getAbsolutePath());

        int pid;
        if (args.length >= 1) {
            pid = Integer.parseInt(args[0]);
        } else {
            System.out.print("Enter target JVM PID: ");
            try (Scanner scanner = new Scanner(System.in)) {
                pid = Integer.parseInt(scanner.nextLine().trim());
            }
        }

        File loader = new File("libloader.dll").getAbsoluteFile();
        File configDir = new File(".").getAbsoluteFile();

        boolean ok = Injector.inject(pid, loader.getPath(), configDir.getPath());
        if (ok) {
            System.out.println("[*] Injection succeeded. Check the target window for [Payload] output.");
        } else {
            System.out.println("[ERROR] Injection failed.");
            System.exit(1);
        }
    }
}
