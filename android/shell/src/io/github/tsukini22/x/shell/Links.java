// Addresses and links of a host: "host:port", "https://..." and "<scheme>://host:port?fp=..&code=.." (plain Java)
package io.github.tsukini22.x.shell;

import java.net.URLDecoder;
import java.util.Locale;

public final class Links {
    private static final String HTTPS = "https://";

    // What an address or a link says
    public static final class Link {
        public final String origin; // "https://host:port"
        public final String fingerprint; // sha256 of the certificate of the host, "" = not given
        public final String code; // pairing code, "" = not given

        Link(String origin, String fingerprint, String code) {
            this.origin = origin;
            this.fingerprint = fingerprint;
            this.code = code;
        }
    }

    private Links() {}

    // "https://host:port" of an address or a link, "" when invalid
    public static String origin(String input, String scheme, int port) {
        String s = input == null ? "" : input.trim();

        if (!scheme.isEmpty() && s.regionMatches(true, 0, scheme + "://", 0, scheme.length() + 3)) s = s.substring(scheme.length() + 3);
        else if (s.regionMatches(true, 0, HTTPS, 0, HTTPS.length())) s = s.substring(HTTPS.length());
        else if (s.contains("://")) return "";

        int end = 0;
        while (end < s.length() && "/?#".indexOf(s.charAt(end)) < 0) ++end;
        return authority(s.substring(0, end), port);
    }

    private static String authority(String text, int port) {
        String host = text;
        String rest = "";

        if (text.startsWith("[")) {
            int close = text.indexOf(']');
            if (close < 0) return "";
            host = text.substring(0, close + 1);
            rest = text.substring(close + 1);
        } else if (text.indexOf(':') != text.lastIndexOf(':')) {
            host = "[" + text + "]"; // bare IPv6
        } else if (text.indexOf(':') >= 0) {
            host = text.substring(0, text.indexOf(':'));
            rest = text.substring(text.indexOf(':'));
        }
        if (!host.matches("\\[[0-9A-Fa-f:.%]+\\]|[\\p{L}\\p{N}._-]+")) return "";
        if (!rest.isEmpty()) {
            if (!rest.matches(":[0-9]{1,5}")) return "";
            port = Integer.parseInt(rest.substring(1));
        }
        return port < 1 || port > 65535 ? "" : HTTPS + host + ":" + port;
    }

    // null when invalid
    public static Link parse(String input, String scheme, int port) {
        String origin = origin(input, scheme, port);

        if (origin.isEmpty()) return null;
        return new Link(origin, clean(parameter(input, "fp")), parameter(input, "code"));
    }

    // Value of a query parameter of a link, "" = absent
    static String parameter(String link, String name) {
        int start = link.indexOf('?');

        if (start < 0) return "";
        String query = link.substring(start + 1);
        if (query.indexOf('#') >= 0) query = query.substring(0, query.indexOf('#'));
        for (String pair: query.split("&")) {
            int equal = pair.indexOf('=');
            if (equal < 0 || !pair.substring(0, equal).equals(name)) continue;
            try {
                return URLDecoder.decode(pair.substring(equal + 1).trim(), "UTF-8");
            } catch (Exception e) {
                return "";
            }
        }
        return "";
    }

    // Hands the pairing code of a link to the page which is loaded (window.xPairingCode and the event "x-pairing-code"),
    // so it is in no URL. "" for anything but a code: a link of another application never writes into a page
    static String codeScript(String code) {
        if (code == null || !code.matches("[A-Za-z0-9 -]{1,64}")) return "";
        return "(function(){var code=\"" + code + "\";window.xPairingCode=code;"
            + "window.dispatchEvent(new CustomEvent(\"x-pairing-code\",{detail:code}));})()";
    }

    // The URL of path on the pinned host, "" when origin is another one or path is not a path
    static String pinnedUrl(String pinned, String origin, String path) {
        if (path == null || !path.startsWith("/") || !path.matches("[^\\x00-\\x20]+") || !sameOrigin(origin, pinned)) return "";
        return origin(pinned, "", 443) + path;
    }

    public static String clean(String fingerprint) {
        return fingerprint == null ? "" : fingerprint.replaceAll("[^0-9A-Fa-f]", "").toLowerCase(Locale.ROOT);
    }

    // An https url of this origin (no port = 443)
    public static boolean sameOrigin(String url, String origin) {
        String a = origin(url, "", 443);

        return !a.isEmpty() && a.equalsIgnoreCase(origin(origin, "", 443));
    }
}
