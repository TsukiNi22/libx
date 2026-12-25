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
##  @file Canonical.java

File Description:
##  What both sides sign: keys sorted, ", " and ": ", ASCII only
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.util.List;
import java.util.Map;
import java.util.TreeMap;

public final class Canonical {
    private Canonical() {}

    static String text(Object value) {
        StringBuilder out = new StringBuilder();

        write(out, value);
        return out.toString();
    }

    private static void write(StringBuilder out, Object value) {
        if (value instanceof Map) {
            TreeMap<String, Object> sorted = new TreeMap<>();
            String separator = "";

            for (Map.Entry<?, ?> entry : ((Map<?, ?>) value).entrySet()) sorted.put((String) entry.getKey(), entry.getValue());
            out.append('{');
            for (Map.Entry<String, Object> entry : sorted.entrySet()) {
                out.append(separator);
                separator = ", ";
                quote(out, entry.getKey());
                out.append(": ");
                write(out, entry.getValue());
            }
            out.append('}');
        } else if (value instanceof List) {
            String separator = "";

            out.append('[');
            for (Object item : (List<?>) value) {
                out.append(separator);
                separator = ", ";
                write(out, item);
            }
            out.append(']');
        } else if (value instanceof String) {
            quote(out, (String) value);
        } else if (value instanceof Integer || value instanceof Long || value instanceof Boolean) {
            out.append(value);
        } else {
            throw new IllegalArgumentException("Not a value of a message");
        }
    }

    private static void quote(StringBuilder out, String value) {
        out.append('"');
        for (int i = 0; i < value.length(); ++i) {
            char c = value.charAt(i);

            if (c == '"' || c == '\\') out.append('\\').append(c);
            else if (c == '\b') out.append("\\b");
            else if (c == '\f') out.append("\\f");
            else if (c == '\n') out.append("\\n");
            else if (c == '\r') out.append("\\r");
            else if (c == '\t') out.append("\\t");
            else if (c < 0x20 || c >= 0x7f) out.append(String.format("\\u%04x", (int) c));
            else out.append(c);
        }
        out.append('"');
    }
}
