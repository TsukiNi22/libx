// What the application says of itself: assets/shell.properties, written by build_apk.sh from its app.conf
package io.github.tsukini22.x.shell;

import android.content.Context;
import android.graphics.Color;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.Reader;
import java.util.Properties;

final class Config {
    private final Properties _values = new Properties();

    final String name; // shown to the user
    final String scheme; // of its links: <scheme>://host:port
    final String preferences; // file of the known hosts
    final String apk; // /app/<apk>.apk on a host
    final String updateSite; // https folder with version.json and <apk>.apk, "" = the host only
    final String startPath; // page of a host
    final String hook; // class of the native code of the application, "" = none
    final String version; // installed
    final int port; // of a host, when the address has none
    final int accent;
    final boolean update;
    final boolean qr;
    final boolean microphone;
    final boolean keepAwake;

    Config(Context context) {
        try (InputStream in = context.getAssets().open("shell.properties"); Reader reader = new InputStreamReader(in, "UTF-8")) {
            this._values.load(reader);
        } catch (Exception e) {
            throw new IllegalStateException("assets/shell.properties: " + e.getMessage(), e);
        }
        String installed = "0";
        try {
            installed = context.getPackageManager().getPackageInfo(context.getPackageName(), 0).versionName;
        } catch (Exception e) { /* unknown: any version is newer */ }
        this.version = installed == null ? "0" : installed;
        this.name = this.get("name", "app");
        this.scheme = this.get("scheme", "xapp");
        this.preferences = this.get("preferences", this.scheme);
        this.apk = this.get("apk", this.scheme);
        this.updateSite = this.get("updateSite", "");
        this.startPath = this.get("startPath", "/");
        this.hook = this.get("hook", "");
        this.port = Integer.parseInt(this.get("port", "443"));
        this.accent = Color.parseColor(this.get("accent", "#3ddc97"));
        this.update = this.get("update", "1").equals("1");
        this.qr = this.get("qr", "1").equals("1");
        this.microphone = this.get("microphone", "0").equals("1");
        this.keepAwake = this.get("keepAwake", "1").equals("1");
    }

    // The value of a key, the fallback when absent or empty
    String get(String key, String fallback) {
        String value = this._values.getProperty(key, "").trim();

        return value.isEmpty() ? fallback : value;
    }

    String userAgent() {
        return this.scheme + "-app/" + this.version;
    }
}
