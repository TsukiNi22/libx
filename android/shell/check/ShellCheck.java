// Tests of the plain Java of the shell, run by check.sh
package io.github.tsukini22.x.shell;

public final class ShellCheck {
    private static int _failures = 0;

    private ShellCheck() {}

    private static void equal(Object expected, Object got, String what) {
        if (expected.equals(got)) return;
        ++_failures;
        System.err.println("FAIL " + what + ": expected '" + expected + "', got '" + got + "'");
    }

    private static String origin(String input) {
        return Links.origin(input, "xdesk", 47800);
    }

    private static void addresses() {
        equal("https://host:47800", origin("host"), "bare host");
        equal("https://host:12", origin("  host:12 "), "host and port");
        equal("https://192.168.1.20:47800", origin("https://192.168.1.20/pad?code=A"), "url");
        equal("https://host:47800", origin("xdesk://host"), "link");
        equal("https://[fe80::1]:47800", origin("fe80::1"), "bare IPv6");
        equal("https://[::1]:9", origin("https://[::1]:9/"), "bracketed IPv6");
        equal("", origin(""), "empty");
        equal("", origin(null), "null");
        equal("", origin("http://host"), "cleartext");
        equal("", origin("other://host"), "scheme of another application");
        equal("", origin("user@host"), "user in the address");
        equal("", origin("host:0"), "port 0");
        equal("", origin("host:70000"), "port too big");
        equal("", origin("host:ab"), "port not a number");
        equal("", origin("[::1"), "open bracket");
        equal("", origin("ho st"), "space");
    }

    private static void links() {
        Links.Link link = Links.parse("xdesk://h:5?fp=AB:cd&code=K7F%2029#x", "xdesk", 47800);

        equal("https://h:5", link.origin, "origin of a link");
        equal("abcd", link.fingerprint, "fingerprint of a link");
        equal("K7F 29", link.code, "code of a link");
        link = Links.parse("h", "xdesk", 47800);
        equal("", link.fingerprint + link.code, "address without parameters");
        equal(true, Links.parse("", "xdesk", 47800) == null, "invalid link");
        equal(true, Links.sameOrigin("https://H:443/a?b#c", "https://h:443"), "same origin, default port");
        equal(false, Links.sameOrigin("https://h:444", "https://h:443"), "another port");
        equal(false, Links.sameOrigin("http://h:443", "https://h:443"), "another scheme");
        equal(false, Links.sameOrigin("https://h.evil:443", "https://h:443"), "another host");
    }

    private static void versions() {
        equal(1, Versions.compare("1.2.10", "1.2.9"), "numbers, not text");
        equal(-1, Versions.compare("1.2", "1.2.0.1"), "build number");
        equal(0, Versions.compare("1.2.0-pre", "1.2"), "suffix");
        equal(0, Versions.compare("x", "0"), "not a number");
    }

    // What a link of another application may write into a page or reach: hostile values
    private static void hostile() {
        equal(true, Links.codeScript("K7F-29Q XM4").contains("var code=\"K7F-29Q XM4\""), "code of a link");
        for (String code: new String[]{"", "a\"b", "a\\b", "\");alert(1);//", "a\nb", "</script>", "é", "a".repeat(65)})
            equal("", Links.codeScript(code), "not a code: " + code);
        equal("", Links.codeScript(null), "no code");

        String pinned = "https://h:5";

        equal("https://h:5/api?x=1", Links.pinnedUrl(pinned, "https://H:5", "/api?x=1"), "path of the pinned host");
        equal("https://h:5/@evil/", Links.pinnedUrl(pinned, pinned, "/@evil/"), "a path stays a path");
        equal("", Links.pinnedUrl(pinned, pinned, "@evil/"), "not a path");
        equal("", Links.pinnedUrl(pinned, pinned, ":6/x"), "a port is not a path");
        equal("", Links.pinnedUrl(pinned, pinned, "/a\r\nX: y"), "line break");
        equal("", Links.pinnedUrl(pinned, "https://evil:5", "/api"), "another host");
        equal("", Links.pinnedUrl(pinned, "https://h:6", "/api"), "another port");
        equal("", Links.pinnedUrl(pinned, "http://h:5", "/api"), "cleartext");
        equal("", Links.pinnedUrl("", "", "/api"), "no pinned host");
    }

    public static void main(String[] arguments) {
        addresses();
        links();
        versions();
        hostile();
        System.out.println(_failures == 0 ? "shell: ok" : "shell: " + _failures + " failure(s)");
        System.exit(_failures == 0 ? 0 : 1);
    }
}
