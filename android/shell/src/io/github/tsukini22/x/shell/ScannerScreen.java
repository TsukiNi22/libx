// QR code scanner: a page of the APK (assets served on a local https origin: a secure context, the camera works there)
package io.github.tsukini22.x.shell;

import android.graphics.Color;
import android.net.Uri;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

final class ScannerScreen extends WebViewClient {
    static final String ORIGIN = "https://appassets.androidplatform.net";
    private static final String CANCEL = "shell-cancel"; // scheme of the cancel button of the page

    private final ShellActivity _app;

    private ScannerScreen(ShellActivity app) {this._app = app;}

    static WebView create(ShellActivity app) {
        WebView view = new WebView(app);
        WebSettings settings = view.getSettings();

        view.setBackgroundColor(Color.BLACK);
        settings.setJavaScriptEnabled(true);
        settings.setMediaPlaybackRequiresUserGesture(false);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        view.setWebChromeClient(new PageClient(app, ORIGIN, false));
        view.setWebViewClient(new ScannerScreen(app));
        view.loadUrl(ORIGIN + "/?lang=" + (Ui.french() ? "fr" : "en") + "&scheme=" + Uri.encode(app.config.scheme)
            + "&accent=" + Uri.encode(String.format("#%06x", app.config.accent & 0xffffff)));
        return view;
    }

    private static WebResourceResponse missing() {
        return new WebResourceResponse("text/plain", "utf-8", 404, "Not Found", null, null);
    }

    @Override
    public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
        Uri uri = request.getUrl();

        if (!ORIGIN.equals(uri.getScheme() + "://" + uri.getHost())) return missing();
        String path = uri.getPath() == null || uri.getPath().equals("/") ? "scan.html" : uri.getPath().substring(1);
        if (!path.equals("scan.html") && !path.equals("jsQR.js")) return missing();
        try {
            return new WebResourceResponse(path.endsWith(".js") ? "text/javascript" : "text/html", "utf-8", this._app.getAssets().open(path));
        } catch (Exception e) {
            return missing();
        }
    }

    // The page navigates to what it read: <scheme>://host:port?fp=..&code=.. or https://host:port/..?code=..
    @Override
    public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
        String url = request.getUrl().toString();
        String scheme = request.getUrl().getScheme() == null ? "" : request.getUrl().getScheme();

        if (Links.sameOrigin(url, ORIGIN)) return false;
        if (scheme.equals(CANCEL)) {
            this._app.ui.post(() -> this._app.showSetup("", this._app.hosts.last()));
            return true;
        }
        Links.Link link = this._app.link(url);
        // A link of a browser is only one of a host with its code or its fingerprint
        boolean known = link != null && (scheme.equals(this._app.config.scheme) || !link.code.isEmpty() || !link.fingerprint.isEmpty());
        this._app.ui.post(() -> {
            if (known) this._app.follow(link, false);
            else this._app.showSetup(Ui.tr("This QR code is not a link of this application", "Ce QR code n'est pas un lien de cette application"), this._app.hosts.last());
        });
        return true;
    }
}
