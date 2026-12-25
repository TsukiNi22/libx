// Native code of an application beside its pages (HOOK of its app.conf, a class with a public constructor without argument)
package io.github.tsukini22.x.shell;

import android.app.Activity;
import android.content.Intent;
import android.webkit.WebView;

public interface Hook {
    // Before the first page of a host is loaded (ex: a JavaScript interface)
    default void opening(Activity activity, WebView web, String origin) {}

    // A page of the pinned host is loaded (never called for another origin)
    default void loaded(Activity activity, WebView web, String origin) {}

    // The view of the host goes away
    default void closed() {}

    // A button of the connect screen, none when empty
    default String entry() {return "";}

    default void chosen(Activity activity) {}

    // The results of the activities started by the hook: any request but 8, the file chooser of the pages
    default void result(Activity activity, int request, int result, Intent data) {}
}
