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
##  @file Frames.java

File Description:
##  Messages of xid: the length on 4 bytes, then a JSON object
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.io.DataInputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import javax.net.ssl.SSLSocket;
import org.json.JSONException;
import org.json.JSONObject;

final class Frames {
    static final int MAX = 262144;
    private static final int DEPTH = 16;

    private Frames() {}

    static void send(OutputStream out, JSONObject message) throws IOException {
        byte[] body = message.toString().getBytes(StandardCharsets.UTF_8);

        out.write(new byte[] {(byte) (body.length >>> 24), (byte) (body.length >>> 16), (byte) (body.length >>> 8), (byte) body.length});
        out.write(body);
        out.flush();
    }

    // The parser of Android recurses: nested deeper than any message of xid is refused before it
    private static boolean shallow(String text) {
        int depth = 0;
        boolean quoted = false;

        for (int i = 0; i < text.length(); ++i) {
            char c = text.charAt(i);

            if (quoted) {
                if (c == '\\') ++i;
                else if (c == '"') quoted = false;
            } else if (c == '"') {
                quoted = true;
            } else if (c == '{' || c == '[') {
                if (++depth > DEPTH) return false;
            } else if (c == '}' || c == ']') {
                --depth;
            }
        }
        return true;
    }

    static JSONObject parse(String text) throws XidFailure {
        if (!shallow(text)) throw new XidFailure(XidFailure.Why.PROTOCOL);
        try {
            return new JSONObject(text);
        } catch (JSONException e) {
            throw new XidFailure(XidFailure.Why.PROTOCOL);
        }
    }

    // Read to the byte: what follows stays in the stream, for the protocol of the application
    static JSONObject receive(SSLSocket socket, int limit, int timeout) throws IOException, XidFailure {
        socket.setSoTimeout(timeout);

        DataInputStream in = new DataInputStream(socket.getInputStream());
        int size = in.readInt();

        if (size < 0 || size > limit) throw new XidFailure(XidFailure.Why.PROTOCOL);

        byte[] body = new byte[size];

        in.readFully(body);
        return parse(new String(body, StandardCharsets.UTF_8));
    }
}
