// Colors, sizes, language and the views shared by the screens
package io.github.tsukini22.x.shell;

import android.content.Context;
import android.graphics.Color;
import android.util.TypedValue;
import android.view.ViewGroup;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.Locale;

final class Ui {
    static final int BG = Color.parseColor("#101315");
    static final int SURFACE = Color.parseColor("#161a1d");
    static final int TEXT = Color.parseColor("#e4e7e9");
    static final int MUTED = Color.parseColor("#8d969d");
    static final int WARN = Color.parseColor("#f0a742");
    static final int ON_ACCENT = Color.parseColor("#07130d");

    private Ui() {}

    static boolean french() {return Locale.getDefault().getLanguage().equals("fr");}

    static String tr(String en, String fr) {return french() ? fr : en;}

    static int dp(Context context, int value) {
        return (int) TypedValue.applyDimension(TypedValue.COMPLEX_UNIT_DIP, value, context.getResources().getDisplayMetrics());
    }

    static TextView text(Context context, String value, int color, int size) {
        TextView view = new TextView(context);

        view.setText(value);
        view.setTextColor(color);
        view.setTextSize(size);
        return view;
    }

    static Button button(Context context, String value, int color, int background) {
        Button button = new Button(context);

        button.setText(value);
        button.setTextColor(color);
        button.setBackgroundColor(background);
        button.setAllCaps(false);
        return button;
    }

    // Full width, the given height (dp, 0 = as needed) and space above (dp)
    static LinearLayout.LayoutParams row(Context context, int height, int above) {
        LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
            height == 0 ? ViewGroup.LayoutParams.WRAP_CONTENT : dp(context, height));

        params.topMargin = dp(context, above);
        return params;
    }
}
