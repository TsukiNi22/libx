// Native code of an application beside its pages (HOOK of its app.conf, a class with a public constructor without argument)
package io.github.tsukini22.x.shell;

import android.app.Activity;
import android.webkit.WebView;

public interface Hook {
    // Before the first page of a host is loaded (ex: a JavaScript interface)
    default void opening(Activity activity, WebView web, String origin) {}

    // A page of the pinned host is loaded (never called for another origin)
    default void loaded(Activity activity, WebView web, String origin) {}

    // The view of the host goes away
    default void closed() {}
}
