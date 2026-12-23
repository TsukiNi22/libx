// The camera (and microphone) of a page, for one origin only, and its file chooser
package io.github.tsukini22.x.shell;

import android.Manifest;
import android.content.Intent;
import android.net.Uri;
import android.webkit.PermissionRequest;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebView;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

final class PageClient extends WebChromeClient {
    static final int FILES = 8; // request of the file chooser

    private final ShellActivity _app;
    private final String _origin; // the only one given the camera
    private final boolean _microphone;
    private ValueCallback<Uri[]> _files; // waiting for the chooser

    PageClient(ShellActivity app, String origin, boolean microphone) {
        this._app = app;
        this._origin = origin;
        this._microphone = microphone;
    }

    @Override
    public void onPermissionRequest(PermissionRequest request) {
        List<String> resources = Arrays.asList(request.getResources());
        List<String> granted = new ArrayList<>();
        List<String> permissions = new ArrayList<>();

        if (resources.contains(PermissionRequest.RESOURCE_VIDEO_CAPTURE)) {
            granted.add(PermissionRequest.RESOURCE_VIDEO_CAPTURE);
            permissions.add(Manifest.permission.CAMERA);
        }
        if (this._microphone && resources.contains(PermissionRequest.RESOURCE_AUDIO_CAPTURE)) {
            granted.add(PermissionRequest.RESOURCE_AUDIO_CAPTURE);
            permissions.add(Manifest.permission.RECORD_AUDIO);
        }
        Uri asked = request.getOrigin();
        if (granted.isEmpty() || asked == null || !Links.sameOrigin(asked.toString(), this._origin)) {
            request.deny();
            return;
        }
        this._app.ui.post(() -> this._app.permissions.with(permissions.toArray(new String[0]),
            () -> request.grant(granted.toArray(new String[0])), request::deny));
    }

    @Override
    public boolean onShowFileChooser(WebView view, ValueCallback<Uri[]> callback, FileChooserParams params) {
        this.files(null);
        this._files = callback;
        try {
            this._app.startActivityForResult(params.createIntent(), FILES);
        } catch (Exception e) {
            this.files(null);
        }
        return true;
    }

    private void files(Uri[] chosen) {
        if (this._files != null) this._files.onReceiveValue(chosen);
        this._files = null;
    }

    void result(int result, Intent data) {
        this.files(FileChooserParams.parseResult(result, data));
    }
}
