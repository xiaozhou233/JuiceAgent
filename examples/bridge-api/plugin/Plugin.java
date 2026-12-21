package plugin;

public class Plugin {
    public static void hello() {
        System.out.println("[Plugin] Hello from plugin.jar (loaded via addToSystemClassLoaderSearch)");
    }
}
