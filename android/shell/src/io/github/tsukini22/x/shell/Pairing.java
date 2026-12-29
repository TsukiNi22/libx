// The first connection to a host: its certificate is read, checked against the link or confirmed by the user, then pinned
package io.github.tsukini22.x.shell;

import android.app.AlertDialog;
import android.graphics.Typeface;
import android.widget.LinearLayout;
import android.widget.TextView;

final class Pairing {
    private final ShellActivity _app;

    Pairing(ShellActivity app) {this._app = app;}

    // expected: fingerprint of the link ("" = none), ask: confirmed by the user even when it matches
    void probe(String origin, String expected, boolean ask) {
        this._app.hosts.remember(origin);
        this._app.showBusy(Ui.tr("Connecting to ", "Connexion à ") + origin);
        new Thread(() -> {
            String seen = "";
            String error = "";
            try {
                seen = Pins.probe(origin);
                if (seen.isEmpty()) error = Ui.tr("No TLS certificate received", "Aucun certificat TLS reçu");
            } catch (Exception e) {
                error = e.getMessage() == null ? e.toString() : e.getMessage();
            }
            final String fingerprint = seen;
            final String failure = error;
            this._app.ui.post(() -> this.answer(origin, expected, fingerprint, failure, ask));
        }).start();
    }

    private void answer(String origin, String expected, String seen, String failure, boolean ask) {
        if (!failure.isEmpty()) {
            this._app.showSetup(Ui.tr("Host unreachable: ", "Hôte injoignable : ") + failure, origin);
            return;
        }
        if (!expected.isEmpty() && !expected.equals(seen)) {
            this._app.showSetup(Ui.tr("The certificate of the host does not match the expected one: possible interception, connection refused.",
                "Le certificat de l'hôte ne correspond pas à celui attendu : interception possible, connexion refusée."), origin);
            return;
        }
        if (!expected.isEmpty() && !ask) {
            this._app.trust(origin, seen);
            return;
        }
        this.confirm(origin, seen);
    }

    void confirm(String origin, String fingerprint) {
        boolean changed = origin.equals(this._app.hosts.host()) && !this._app.hosts.pin().isEmpty() && !this._app.hosts.pin().equals(fingerprint);
        TextView message = new TextView(this._app);
        TextView code = new TextView(this._app);
        LinearLayout box = new LinearLayout(this._app);

        message.setPadding(Ui.dp(this._app, 24), Ui.dp(this._app, 12), Ui.dp(this._app, 24), 0);
        message.setTextColor(changed ? Ui.colors(this._app).warn : Ui.colors(this._app).text);
        message.setText(origin + "\n\n" + (changed
            ? Ui.tr("WARNING: the certificate of this host CHANGED. Only accept if you regenerated it on the host.", "ATTENTION : le certificat de cet hôte a CHANGÉ. N'acceptez que si vous l'avez régénéré sur l'hôte.")
            : Ui.tr("Compare this fingerprint with the one shown on the host screen:", "Comparez cette empreinte avec celle affichée sur l'écran de l'hôte :")) + "\n");
        code.setTypeface(Typeface.MONOSPACE);
        code.setTextIsSelectable(true);
        code.setTextColor(this._app.config.accent);
        code.setText(Pins.pretty(fingerprint));
        code.setPadding(Ui.dp(this._app, 24), 0, Ui.dp(this._app, 24), Ui.dp(this._app, 8));
        box.setOrientation(LinearLayout.VERTICAL);
        box.addView(message);
        box.addView(code);
        new AlertDialog.Builder(this._app)
            .setTitle(Ui.tr("Trust this host?", "Faire confiance à cet hôte ?"))
            .setView(box)
            .setCancelable(false)
            .setPositiveButton(Ui.tr("Trust", "Faire confiance"), (dialog, which) -> this._app.trust(origin, fingerprint))
            .setNegativeButton(Ui.tr("Cancel", "Annuler"), (dialog, which) -> this._app.showSetup("", origin))
            .show();
    }
}
