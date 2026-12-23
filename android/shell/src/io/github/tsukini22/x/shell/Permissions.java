// The runtime permissions, asked when a feature needs them
package io.github.tsukini22.x.shell;

import android.app.Activity;
import android.content.pm.PackageManager;
import android.os.Build;

final class Permissions {
    static final int REQUEST = 7;

    private final Activity _activity;
    private Runnable _granted; // waiting for the answer
    private Runnable _denied;

    Permissions(Activity activity) {this._activity = activity;}

    private boolean has(String[] permissions) {
        if (Build.VERSION.SDK_INT < 23) return true;
        for (String permission: permissions)
            if (this._activity.checkSelfPermission(permission) != PackageManager.PERMISSION_GRANTED) return false;
        return true;
    }

    void with(String[] permissions, Runnable granted, Runnable denied) {
        if (this.has(permissions)) {
            granted.run();
            return;
        }
        if (this._denied != null) this._denied.run(); // one question at a time: the older one is dropped
        this._granted = granted;
        this._denied = denied;
        this._activity.requestPermissions(permissions, REQUEST);
    }

    void result(int request, int[] results) {
        if (request != REQUEST) return;

        boolean all = results.length > 0;
        for (int result: results) all = all && result == PackageManager.PERMISSION_GRANTED;
        Runnable next = all ? this._granted : this._denied;
        this._granted = null;
        this._denied = null;
        if (next != null) next.run();
    }
}
