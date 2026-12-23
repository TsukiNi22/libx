// What the shell offers to the native code of an application (its HOOK, its own activities)
package io.github.tsukini22.x.shell;

import android.content.Context;
import javax.net.ssl.HttpsURLConnection;

public final class Shell {
    private Shell() {}

    // A connection to path of the pinned host which trusts ONLY the certificate accepted for it, without redirects.
    // Refused when no host is pinned (the certificates of the system never decide) or origin is another host
    public static HttpsURLConnection openPinned(Context context, String origin, String path) throws Exception {
        Config config = new Config(context);
        Hosts hosts = new Hosts(context.getSharedPreferences(config.preferences, Context.MODE_PRIVATE));
        String pin = hosts.pin();

        if (pin.isEmpty()) throw new IllegalStateException("no pinned host");

        String url = Links.pinnedUrl(hosts.host(), origin, path);

        if (url.isEmpty()) throw new IllegalArgumentException("not a path of the pinned host");

        HttpsURLConnection connection = Pins.open(url, pin, config.userAgent());

        connection.setInstanceFollowRedirects(false);
        return connection;
    }
}
