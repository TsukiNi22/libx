// The connect screen: address, recent hosts, QR code
package io.github.tsukini22.x.shell;

import android.graphics.Typeface;
import android.text.InputType;
import android.view.Gravity;
import android.view.View;
import android.view.inputmethod.EditorInfo;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

final class SetupScreen {
    private SetupScreen() {}

    // A text of the screen, the application may give its own (EYEBROW, TITLE, LEAD and their _FR)
    private static String word(ShellActivity app, String key, String en, String fr) {
        return Ui.french() ? app.config.get(key + "Fr", fr) : app.config.get(key, en);
    }

    static View create(ShellActivity app, String error, String current) {
        ScrollView scroll = new ScrollView(app);
        LinearLayout box = new LinearLayout(app);
        String example = "192.168.1.20:" + app.config.port;
        Ui.Colors theme = Ui.colors(app);

        scroll.setFillViewport(true);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setGravity(Gravity.CENTER_VERTICAL);
        box.setPadding(Ui.dp(app, 24), Ui.dp(app, 24), Ui.dp(app, 24), Ui.dp(app, 24));

        TextView eyebrow = Ui.text(app, word(app, "eyebrow", app.config.name, app.config.name), Ui.readable(app.config.accent, theme), 12);
        eyebrow.setLetterSpacing(0.1f);
        box.addView(eyebrow);
        TextView title = Ui.text(app, word(app, "title", "Connect to a host", "Se connecter à un hôte"), theme.text, 26);
        title.setTypeface(Typeface.DEFAULT_BOLD);
        title.setPadding(0, Ui.dp(app, 4), 0, Ui.dp(app, 8));
        box.addView(title);
        box.addView(Ui.text(app, word(app, "lead", "Address shown on the host, for example " + example + ".",
            "Adresse affichée sur l'hôte, par exemple " + example + "."), theme.muted, 15));

        EditText input = new EditText(app);
        input.setHint("https://" + example);
        input.setText(current == null ? "" : current);
        input.setTextColor(theme.text);
        input.setHintTextColor(theme.muted);
        input.setSingleLine(true);
        input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_URI);
        input.setImeOptions(EditorInfo.IME_ACTION_GO);
        input.setBackgroundColor(theme.surface);
        input.setPadding(Ui.dp(app, 14), Ui.dp(app, 12), Ui.dp(app, 14), Ui.dp(app, 12));
        box.addView(input, Ui.row(app, 0, 18));

        TextView warning = Ui.text(app, "", theme.warn, 14);
        warning.setPadding(0, Ui.dp(app, 10), 0, 0);
        box.addView(warning);
        show(warning, error);
        recent(app, box, input, current, theme);

        Runnable submit = () -> {
            Links.Link link = app.link(input.getText().toString());
            if (link == null) show(warning, Ui.tr("Invalid address", "Adresse invalide"));
            else app.follow(link, false);
        };
        Button go = Ui.button(app, Ui.tr("Connect", "Se connecter"), Ui.DARK.onAccent, app.config.accent);
        go.setOnClickListener(view -> submit.run());
        box.addView(go, Ui.row(app, 48, 16));
        input.setOnEditorActionListener((view, action, event) -> {
            submit.run();
            return true;
        });

        if (app.config.qr) {
            Button scan = Ui.button(app, Ui.tr("Scan the QR code of the host", "Scanner le QR code de l'hôte"), theme.text, theme.surface);
            scan.setOnClickListener(view -> app.scan(() -> show(warning, Ui.tr("Camera refused: type the address, or open the link with the camera application.",
                "Caméra refusée : tapez l'adresse, ou ouvrez le lien avec l'application appareil photo."))));
            box.addView(scan, Ui.row(app, 48, 10));
        }
        String label = app.hook().entry();

        if (!label.isEmpty()) {
            Button entry = Ui.button(app, label, theme.text, theme.surface);
            entry.setOnClickListener(view -> app.hook().chosen(app));
            box.addView(entry, Ui.row(app, 48, 10));
        }
        scroll.addView(box);
        return scroll;
    }

    private static void show(TextView warning, String error) {
        boolean empty = error == null || error.isEmpty();

        warning.setText(empty ? "" : error);
        warning.setVisibility(empty ? View.GONE : View.VISIBLE);
    }

    // Recent addresses: a tap connects, a long press removes it
    private static void recent(ShellActivity app, LinearLayout box, EditText input, String current, Ui.Colors theme) {
        for (String origin: app.hosts.recent()) {
            Button chip = Ui.button(app, origin.replaceFirst("^https://", ""), origin.equals(current) ? Ui.readable(app.config.accent, theme) : theme.text, theme.surface);
            chip.setTypeface(Typeface.MONOSPACE);
            chip.setGravity(Gravity.CENTER_VERTICAL | Gravity.START);
            chip.setPadding(Ui.dp(app, 14), 0, Ui.dp(app, 14), 0);
            chip.setOnClickListener(view -> {
                Links.Link link = app.link(origin);
                input.setText(origin);
                if (link != null) app.follow(link, false);
            });
            chip.setOnLongClickListener(view -> {
                app.hosts.forget(origin);
                box.removeView(chip);
                return true;
            });
            box.addView(chip, Ui.row(app, 44, 6));
        }
    }
}
