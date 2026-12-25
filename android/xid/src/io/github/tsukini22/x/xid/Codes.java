/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file Codes.java

File Description:
##  What a QR code or a user gives to pair
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.util.Locale;

public final class Codes {
    public static final int DIGITS = 6;
    public static final int QR_LENGTH = 26;
    private static final String ALPHABET = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"; // Crockford base32

    public static final class Target {
        public final String host;
        public final int port;
        public final String id; // "": unknown (typed code)
        public final String code;

        Target(String host, int port, String id, String code) {
            this.host = host;
            this.port = port;
            this.id = id;
            this.code = code;
        }
    }

    private Codes() {}

    public static String normal(String text) {
        return text.toUpperCase(Locale.ROOT).replace(" ", "").replace("-", "").replace('O', '0').replace('I', '1').replace('L', '1');
    }

    public static boolean typed(String code) {return code.length() == DIGITS && code.matches("[0-9]+");}

    public static boolean secret(String code) {
        if (code.length() != QR_LENGTH) return false;
        for (int i = 0; i < code.length(); ++i) if (ALPHABET.indexOf(code.charAt(i)) < 0) return false;
        return true;
    }

    private static int port(String text) {
        if (!text.matches("[0-9]{1,5}")) return 0;

        int port = Integer.parseInt(text);

        return port <= 65535 ? port : 0;
    }

    // "host:port" or "[v6]:port", null: neither
    public static Target address(String text, String id, String code) {
        int colon = text.lastIndexOf(':');

        if (colon < 1) return null;

        String host = text.substring(0, colon).trim();
        int port = port(text.substring(colon + 1).trim());

        if (host.length() > 2 && host.startsWith("[") && host.endsWith("]")) host = host.substring(1, host.length() - 1);
        return host.isEmpty() || port == 0 ? null : new Target(host, port, id, code);
    }

    // xid:1?a=host:port&h=<id>&c=<secret>
    public static Target qr(String text) {
        String head = "xid:1?";
        String address = "";
        String id = "";
        String code = "";

        if (text == null || !text.startsWith(head) || text.length() > 512) return null;
        for (String field : text.substring(head.length()).split("&")) {
            if (field.startsWith("a=")) address = field.substring(2);
            if (field.startsWith("h=")) id = field.substring(2);
            if (field.startsWith("c=")) code = field.substring(2);
        }
        if (!id.matches("[0-9a-f]{64}") || !secret(code)) return null;
        return address(address, id, code);
    }
}
