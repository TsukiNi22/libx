// Colors, sizes, language and the views shared by the screens
package io.github.tsukini22.x.shell;

import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Color;
import android.util.TypedValue;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.Locale;

public final class Ui {
    // The colors of the suite in one theme (design/colors.json)
    public static final class Colors {
        public final int bg;
        public final int surface;
        public final int border;
        public final int text;
        public final int muted;
        public final int accent;
        public final int onAccent;
        public final int warn;

        private Colors(String... values) {
            this.bg = Color.parseColor(values[0]);
            this.surface = Color.parseColor(values[1]);
            this.border = Color.parseColor(values[2]);
            this.text = Color.parseColor(values[3]);
            this.muted = Color.parseColor(values[4]);
            this.accent = Color.parseColor(values[5]);
            this.onAccent = Color.parseColor(values[6]);
            this.warn = Color.parseColor(values[7]);
        }
    }

    public static final Colors DARK = new Colors("#101315", "#161a1d", "#2a3035", "#e4e7e9", "#8d969d", "#3ddc97", "#07130d", "#f0a742");
    public static final Colors LIGHT = new Colors("#f2f0eb", "#fbfaf7", "#d3cec4", "#1b1e20", "#565b5f", "#08704c", "#ffffff", "#85500a");

    // The screens of the shell are dark
    static final int BG = Color.parseColor("#101315");
    static final int SURFACE = Color.parseColor("#161a1d");
    static final int TEXT = Color.parseColor("#e4e7e9");
    static final int MUTED = Color.parseColor("#8d969d");
    static final int WARN = Color.parseColor("#f0a742");
    static final int ON_ACCENT = Color.parseColor("#07130d");

    private Ui() {}

    // The theme of the system
    public static Colors colors(Context context) {
        int night = context.getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK;

        return night == Configuration.UI_MODE_NIGHT_NO ? LIGHT : DARK;
    }

    public static boolean french() {return Locale.getDefault().getLanguage().equals("fr");}

    public static String tr(String en, String fr) {return french() ? fr : en;}

    public static int dp(Context context, int value) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value, context.getResources().getDisplayMetrics());
    }

    public static TextView text(Context context, String value, int color, int size) {
        TextView view = new TextView(context);

        view.setText(value);
        view.setTextColor(color);
        view.setTextSize(size);
        return view;
    }

    public static Button button(Context context, String value, int color, int background) {
        Button button = new Button(context);

        button.setText(value);
        button.setTextColor(color);
        button.setBackgroundColor(background);
        button.setAllCaps(false);
        return button;
    }

    // Full width, the given height (dp, 0 = as needed) and space above (dp)
    public static LinearLayout.LayoutParams row(Context context, int height, int above) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
            height == 0 ? ViewGroup.LayoutParams.WRAP_CONTENT : dp(context, height));

        params.topMargin = dp(context, above);
        return params;
    }
}
