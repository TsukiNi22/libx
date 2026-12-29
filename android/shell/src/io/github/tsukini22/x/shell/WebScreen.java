// The pages of the pinned host in a WebView
package io.github.tsukini22.x.shell;

import android.content.Intent;
import android.net.Uri;
import android.net.http.SslError;
import android.webkit.SslErrorHandler;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;

final class WebScreen extends WebViewClient {
    private final ShellActivity _app;
    private final String _origin;
    private final String _fingerprint;
    private String _code = ""; // of a link, handed to the first page loaded, then forgotten
    final WebView view;
    final PageClient client; // camera and files of the pages

    WebScreen(ShellActivity app, String origin, String fingerprint) {
        this._app = app;
        this._origin = origin;
        this._fingerprint = fingerprint;
        this.view = new WebView(app);
        this.client = new PageClient(app, origin, app.config.microphone);
        this.view.setBackgroundColor(Ui.colors(app).bg);

        WebSettings settings = this.view.getSettings();
        settings.setJavaScriptEnabled(true);
        settings.setDomStorageEnabled(true);
        settings.setMediaPlaybackRequiresUserGesture(false);
        settings.setAllowFileAccess(false);
        settings.setAllowContentAccess(false);
        settings.setSupportZoom(false);
        settings.setUserAgentString(settings.getUserAgentString() + " " + app.config.userAgent());
        this.view.setWebViewClient(this);
        this.view.setWebChromeClient(this.client);
        this.view.setDownloadListener((url, agent, disposition, mime, length) -> {
            if (Links.sameOrigin(url, this._origin)) app.update(true);
        });
    }

    // The code never goes in the URL (histories, logs): the page is given it once loaded
    void load(String code) {
        this._code = code;
        this.view.loadUrl(this._origin + this._app.config.startPath);
    }

    // Self-signed host: accepted ONLY for the pinned certificate
    @Override
    public void onReceivedSslError(WebView web, SslErrorHandler handler, SslError error) {
        String seen = Pins.fingerprintOf(error.getCertificate());

        if (Pins.same(seen, this._fingerprint)) {
            handler.proceed();
            return;
        }
        handler.cancel();
        if (!seen.isEmpty() && Links.sameOrigin(error.getUrl(), this._origin)) this._app.ui.post(() -> new Pairing(this._app).confirm(this._origin, seen));
    }

    // The pages of the host stay here, the web and mail links go to their application
    @Override
    public boolean shouldOverrideUrlLoading(WebView web, WebResourceRequest request) {
        Uri uri = request.getUrl();
        String scheme = uri.getScheme() == null ? "" : uri.getScheme();

        if (Links.sameOrigin(uri.toString(), this._origin)) {
            if (uri.getPath() == null || !uri.getPath().startsWith("/app/" + this._app.config.apk + ".apk")) return false;
            this._app.update(true);
            return true;
        }
        if (scheme.equals("http") || scheme.equals("https") || scheme.equals("mailto")) {
            try {
                this._app.startActivity(new Intent(Intent.ACTION_VIEW, uri));
            } catch (Exception e) { /* no application for it */ }
        }
        return true;
    }

    @Override
    public void onReceivedError(WebView web, WebResourceRequest request, WebResourceError error) {
        if (!request.isForMainFrame()) return;
        this._app.ui.post(() -> this._app.showSetup(Ui.tr("Host unreachable: ", "Hôte injoignable : ") + error.getDescription(), this._origin));
    }

    @Override
    public void onPageFinished(WebView web, String url) {
        if (!Links.sameOrigin(url, this._origin)) return;

        String script = Links.codeScript(this._code);

        this._code = "";
        if (!script.isEmpty()) web.evaluateJavascript(script, null);
        this._app.loaded(web, this._origin);
    }
}
