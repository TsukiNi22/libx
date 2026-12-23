// The hosts of the preferences: the pinned one, the last one tried and the recent ones
package io.github.tsukini22.x.shell;

import android.content.SharedPreferences;
import java.util.ArrayList;
import java.util.List;

final class Hosts {
    private static final int RECENT_MAX = 5; // addresses kept on the connect screen

    private final SharedPreferences _prefs;

    Hosts(SharedPreferences prefs) {this._prefs = prefs;}

    String host() {return this._prefs.getString("host", "");}

    String pin() {return this._prefs.getString("fp", "");}

    // Last address tried (even a failed one), else the pinned host: the default of the connect screen
    String last() {
        String last = this._prefs.getString("last", "");

        return last.isEmpty() ? this.host() : last;
    }

    // Addresses tried, the newest first
    List<String> recent() {
        List<String> out = new ArrayList<>();

        for (String h: this._prefs.getString("recent", "").split("\n"))
            if (!h.isEmpty() && !out.contains(h)) out.add(h);
        if (!this.host().isEmpty() && !out.contains(this.host())) out.add(this.host());
        return out;
    }

    void save(String origin, String fingerprint) {
        this._prefs.edit().putString("host", origin).putString("fp", fingerprint).apply();
    }

    void remember(String origin) {
        List<String> recent = this.recent();

        recent.remove(origin);
        recent.add(0, origin);
        while (recent.size() > RECENT_MAX) recent.remove(recent.size() - 1);
        this._prefs.edit().putString("last", origin).putString("recent", String.join("\n", recent)).apply();
    }

    void forget(String origin) {
        List<String> recent = this.recent();

        recent.remove(origin);
        SharedPreferences.Editor edit = this._prefs.edit().putString("recent", String.join("\n", recent));
        if (origin.equals(this._prefs.getString("last", ""))) edit.remove("last");
        edit.apply();
    }
}
