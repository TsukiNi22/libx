// The application: the connect screen, the QR code scanner and the pages of the pinned host; build_apk.sh derives <id>.MainActivity from it
package io.github.tsukini22.x.shell;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.Intent;
import android.graphics.Insets;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.webkit.WebView;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.window.OnBackInvokedDispatcher;
import java.util.function.Consumer;

public class ShellActivity extends Activity {
    final Handler ui = new Handler(Looper.getMainLooper());
    final Permissions permissions = new Permissions(this);
    Config config;
    Hosts hosts;

    private FrameLayout _root;
    private WebScreen _web; // null: another screen
    private WebView _scanner; // null: another screen
    private WebView _overlay; // scanner of the application, over the screen of the moment
    private Consumer<String> _found; // waits for the text of the overlay
    private Hook _hook = new Hook() {};
    private String _code = ""; // of a link, given to the pages once
    private boolean _updateChecked = false;

    // ---------------------------------------------------------------- //
    // Life cycle

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        this.config = new Config(this);
        this.hosts = new Hosts(this.getSharedPreferences(this.config.preferences, MODE_PRIVATE));
        this.loadHook();
        if (this.config.keepAwake) this.getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        this._root = new FrameLayout(this);
        this.paint(Ui.DARK);
        this._root.setOnApplyWindowInsetsListener(ShellActivity::pad);
        this.setContentView(this._root);
        if (Build.VERSION.SDK_INT >= 33)
            this.getOnBackInvokedDispatcher().registerOnBackInvokedCallback(OnBackInvokedDispatcher.PRIORITY_DEFAULT, this::back);
        if (!this.open(this.getIntent())) this.start();
    }

    // Edge to edge (target 35+): the content is padded by the system bars and the keyboard
    @SuppressWarnings("deprecation")
    private static WindowInsets pad(View view, WindowInsets insets) {
        if (Build.VERSION.SDK_INT >= 30) {
            Insets bars = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.ime() | WindowInsets.Type.displayCutout());
            view.setPadding(bars.left, bars.top, bars.right, bars.bottom);
        } else {
            view.setPadding(insets.getSystemWindowInsetLeft(), insets.getSystemWindowInsetTop(), insets.getSystemWindowInsetRight(), insets.getSystemWindowInsetBottom());
        }
        return insets;
    }

    private void loadHook() {
        if (this.config.hook.isEmpty()) return;
        try {
            this._hook = Class.forName(this.config.hook).asSubclass(Hook.class).getDeclaredConstructor().newInstance();
        } catch (Exception e) {
            throw new IllegalStateException("HOOK " + this.config.hook + ": " + e.getMessage(), e);
        }
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        this.setIntent(intent);
        this.open(intent);
    }

    @Override
    @SuppressWarnings("deprecation")
    public void onBackPressed() {
        this.back();
    }

    private void back() {
        if (this._overlay != null) {
            this.scanned("");
            return;
        }
        if (this._scanner != null) {
            this.showSetup("", this.hosts.last());
            return;
        }
        if (this._web == null) {
            this.finish();
            return;
        }
        if (this._web.view.canGoBack()) {
            this._web.view.goBack();
            return;
        }
        new AlertDialog.Builder(this)
            .setTitle(this.config.name)
            .setItems(new CharSequence[]{Ui.tr("Leave the application", "Quitter l'application"), Ui.tr("Change host", "Changer d'hôte"), Ui.tr("Stay", "Rester")},
                (dialog, which) -> {
                    if (which == 0) this.finish();
                    else if (which == 1) this.showSetup("", this.hosts.last());
                })
            .show();
    }

    @Override
    protected void onDestroy() {
        this.clear();
        super.onDestroy();
    }

    @Override
    public void onRequestPermissionsResult(int request, String[] asked, int[] results) {
        super.onRequestPermissionsResult(request, asked, results);
        this.permissions.result(request, results);
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request != PageClient.FILES) this._hook.result(this, request, result, data);
        else if (this._web != null) this._web.client.result(result, data);
    }

    Hook hook() {return this._hook;}

    // ---------------------------------------------------------------- //
    // Hosts

    // An address or a link of this application, null when invalid
    Links.Link link(String text) {
        return Links.parse(text, this.config.scheme, this.config.port);
    }

    // A <scheme>:// link opened from outside of the application
    private boolean open(Intent intent) {
        if (intent == null || intent.getData() == null || !this.config.scheme.equals(intent.getData().getScheme())) return false;
        Links.Link link = this.link(intent.getData().toString());
        if (link == null) this.showSetup(Ui.tr("Invalid link", "Lien invalide"), this.hosts.last());
        else this.follow(link, true);
        return true;
    }

    private void start() {
        if (this.hosts.host().isEmpty() || this.hosts.pin().isEmpty()) this.showSetup("", this.hosts.last());
        else this.openWeb();
    }

    // external: a link of another application, it never pins a certificate without the user
    void follow(Links.Link link, boolean external) {
        boolean saved = link.origin.equals(this.hosts.host()) && !this.hosts.pin().isEmpty();
        String expected = link.fingerprint;

        if (expected.isEmpty() && saved) expected = this.hosts.pin(); // same host: the pinned certificate must still match
        this._code = link.code;
        if (saved && expected.equals(this.hosts.pin())) {
            this.hosts.remember(link.origin);
            this.openWeb();
            return;
        }
        new Pairing(this).probe(link.origin, expected, external);
    }

    void trust(String origin, String fingerprint) {
        this.hosts.save(origin, fingerprint);
        this._updateChecked = false;
        this.openWeb();
    }

    // ---------------------------------------------------------------- //
    // Screens

    private void clear() {
        this.scanned("");
        if (this._web != null) {
            this._hook.closed();
            this._web.view.destroy();
            this._web = null;
        }
        if (this._scanner != null) {
            this._scanner.destroy();
            this._scanner = null;
        }
        if (this._root != null) {
            this._root.removeAllViews();
            this.paint(Ui.DARK);
        }
    }

    // Background and system bars: the own screens of the shell follow the theme of the system, the page stays on dark
    @SuppressWarnings("deprecation")
    private void paint(Ui.Colors theme) {
        int bars = theme == Ui.LIGHT ? View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR | View.SYSTEM_UI_FLAG_LIGHT_NAVIGATION_BAR : 0;

        this._root.setBackgroundColor(theme.bg);
        this.getWindow().setStatusBarColor(theme.bg);
        this.getWindow().setNavigationBarColor(theme.bg);
        this.getWindow().getDecorView().setSystemUiVisibility(bars);
    }

    private void show(View view) {
        this._root.addView(view, new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }

    void showBusy(String text) {
        TextView view = Ui.text(this, text, Ui.colors(this).muted, 16);

        view.setGravity(Gravity.CENTER);
        view.setPadding(Ui.dp(this, 24), 0, Ui.dp(this, 24), 0);
        this.clear();
        this.paint(Ui.colors(this));
        this.show(view);
    }

    void showSetup(String error, String current) {
        this.clear();
        this.paint(Ui.colors(this));
        this.show(SetupScreen.create(this, error, current));
    }

    void scan(Runnable refused) {
        this.permissions.with(new String[]{Manifest.permission.CAMERA}, () -> {
            this.clear();
            this._scanner = ScannerScreen.create(this, "");
            this.show(this._scanner);
        }, refused);
    }

    // For the hook: the certificate fingerprint pinned for this origin, "" when it has none
    public String pinned(String origin) {
        return origin.equals(this.hosts.host()) ? this.hosts.pin() : "";
    }

    // For the hook: scans a QR code whose text starts with prefix ("xid:1?"), over the screen of the moment. found gets
    // "" when cancelled or when the camera is refused. Needs QR=1 or CAMERA=1
    public void scan(String prefix, Consumer<String> found) {
        this.permissions.with(new String[]{Manifest.permission.CAMERA}, () -> {
            this.scanned("");
            this._found = found;
            this._overlay = ScannerScreen.create(this, prefix);
            this.show(this._overlay);
        }, () -> found.accept(""));
    }

    void scanned(String text) {
        Consumer<String> found = this._found;

        if (this._overlay == null) return;
        this._root.removeView(this._overlay);
        this._overlay.destroy();
        this._overlay = null;
        this._found = null;
        found.accept(text);
    }

    private void openWeb() {
        this.clear();
        final String origin = this.hosts.host();
        this._web = new WebScreen(this, origin, this.hosts.pin());
        this._hook.opening(this, this._web.view, origin);
        this.show(this._web.view);
        this._web.load(this._code);
        this._code = "";
        if (!this._updateChecked) {
            this._updateChecked = true;
            this.update(false);
        }
    }

    void loaded(WebView web, String origin) {
        if (this._web != null && this._web.view == web) this._hook.loaded(this, web, origin);
    }

    void update(boolean asked) {
        new Updater(this).check(asked);
    }
}
