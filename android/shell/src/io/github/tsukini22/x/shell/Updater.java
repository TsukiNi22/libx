// The newest application, from the pinned host or the website of the application, checked then installed over this one
package io.github.tsukini22.x.shell;

import android.app.AlertDialog;
import android.app.PendingIntent;
import android.content.Intent;
import android.content.pm.PackageInstaller;
import android.os.Build;
import android.widget.Toast;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.security.MessageDigest;
import java.util.Locale;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;

final class Updater {
    private static final long SIZE_MAX = 200L * 1024 * 1024;
    private static final int DOWNLOAD_TIMEOUT = 60000; // ms

    // Where a version is offered
    private static final class Offer {
        String version = "";
        String url = ""; // of the APK
        String fingerprint = ""; // pin of the host, "" = the website
        String sha256 = ""; // given by the website
    }

    private final ShellActivity _app;

    Updater(ShellActivity app) {this._app = app;}

    // asked: the user wants an answer even when nothing is new
    void check(boolean asked) {
        final String origin = this._app.hosts.host();
        final String fingerprint = this._app.hosts.pin();

        if (!this._app.config.update) return;
        new Thread(() -> {
            Offer host = this.fromHost(origin, fingerprint);
            Offer site = this.fromSite();
            // The same version: the host (nearer)
            Offer best = !site.version.isEmpty() && (host.version.isEmpty() || Versions.compare(site.version, host.version) > 0) ? site : host;
            this._app.ui.post(() -> this.propose(best, asked));
        }).start();
    }

    private Offer fromHost(String origin, String fingerprint) {
        Offer offer = new Offer();

        if (origin.isEmpty() || fingerprint.isEmpty()) return offer;
        try {
            offer.version = Pins.text(origin + "/app/version", fingerprint, this._app.config.userAgent(), 64);
        } catch (Exception e) {
            offer.version = "";
        }
        offer.url = origin + "/app/" + this._app.config.apk + ".apk";
        offer.fingerprint = fingerprint;
        return offer;
    }

    // <UPDATE_SITE>version.json: {"version": "x.y.z.n", "sha256": "..."}
    private Offer fromSite() {
        Offer offer = new Offer();
        String site = this._app.config.updateSite;

        if (!site.startsWith("https://")) return offer;
        try {
            JSONObject answer = new JSONObject(Pins.text(site + "version.json", "", this._app.config.userAgent(), 4096));
            offer.sha256 = answer.optString("sha256", "").toLowerCase(Locale.ROOT);
            if (offer.sha256.length() == 64) offer.version = answer.optString("version", "");
        } catch (Exception e) {
            offer.version = "";
        }
        offer.url = site + this._app.config.apk + ".apk";
        return offer;
    }

    private void propose(Offer offer, boolean asked) {
        if (this._app.isFinishing()) return;
        if (offer.version.isEmpty() || Versions.compare(offer.version, this._app.config.version) <= 0) {
            if (asked) this.tell(offer.version.isEmpty() ? Ui.tr("No update available", "Aucune mise à jour disponible")
                : this._app.config.name + Ui.tr(" is up to date (", " est à jour (") + this._app.config.version + ")");
            return;
        }
        new AlertDialog.Builder(this._app)
            .setTitle(Ui.tr("Update available", "Mise à jour disponible"))
            .setMessage(this._app.config.version + " -> " + offer.version + "\n\n" + (offer.fingerprint.isEmpty()
                ? Ui.tr("From the website of the application (sha256 and signature checked).", "Depuis le site de l'application (sha256 et signature vérifiés).")
                : Ui.tr("From the host (pinned certificate, signature checked).", "Depuis l'hôte (certificat épinglé, signature vérifiée).")))
            .setPositiveButton(Ui.tr("Update", "Mettre à jour"), (dialog, which) -> this.download(offer))
            .setNegativeButton(Ui.tr("Later", "Plus tard"), null)
            .show();
    }

    private void tell(String text) {
        Toast.makeText(this._app, text, Toast.LENGTH_LONG).show();
    }

    private void download(Offer offer) {
        this.tell(Ui.tr("Downloading the update...", "Téléchargement de la mise à jour..."));
        new Thread(() -> {
            File apk = new File(this._app.getCacheDir(), "update.apk");
            try {
                this.fetch(offer, apk);
                ApkCheck.verify(this._app, apk);
                this.install(apk);
            } catch (Exception e) {
                String error = e.getMessage() == null ? e.toString() : e.getMessage();
                this._app.ui.post(() -> this.tell(Ui.tr("Update failed: ", "Échec de la mise à jour : ") + error));
            } finally {
                apk.delete(); // the session holds its own copy
            }
        }).start();
    }

    private void fetch(Offer offer, File apk) throws Exception {
        HttpsURLConnection connection = Pins.open(offer.url, offer.fingerprint, this._app.config.userAgent());
        MessageDigest digest = MessageDigest.getInstance("SHA-256");

        connection.setReadTimeout(DOWNLOAD_TIMEOUT);
        try {
            if (connection.getResponseCode() != 200) throw new Exception("HTTP " + connection.getResponseCode());
            try (InputStream in = connection.getInputStream(); OutputStream out = new FileOutputStream(apk)) {
                byte[] buffer = new byte[65536];
                long size = 0;
                for (int n; (n = in.read(buffer)) > 0;) {
                    size += n;
                    if (size > SIZE_MAX) throw new Exception("the file is too big");
                    out.write(buffer, 0, n);
                    digest.update(buffer, 0, n);
                }
            }
        } finally {
            connection.disconnect();
        }
        if (!offer.sha256.isEmpty() && !offer.sha256.equals(Pins.hex(digest.digest()))) throw new Exception("the downloaded file does not match its sha256");
    }

    // PackageInstaller session: the system asks the user (InstallReceiver opens its confirmation)
    private void install(File apk) throws Exception {
        PackageInstaller installer = this._app.getPackageManager().getPackageInstaller();
        PackageInstaller.SessionParams params = new PackageInstaller.SessionParams(PackageInstaller.SessionParams.MODE_FULL_INSTALL);

        params.setAppPackageName(this._app.getPackageName());
        int id = installer.createSession(params);
        try (PackageInstaller.Session session = installer.openSession(id)) {
            try (InputStream in = new FileInputStream(apk); OutputStream out = session.openWrite("update.apk", 0, apk.length())) {
                byte[] buffer = new byte[65536];
                for (int n; (n = in.read(buffer)) > 0;) out.write(buffer, 0, n);
                session.fsync(out);
            }
            Intent intent = new Intent(this._app, InstallReceiver.class);
            int flags = PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT >= 31 ? PendingIntent.FLAG_MUTABLE : 0);
            session.commit(PendingIntent.getBroadcast(this._app, id, intent, flags).getIntentSender());
        }
    }
}
