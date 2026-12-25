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
##  @file SignedList.java

File Description:
##  The list a computer signed: its devices, their rights, the revoked ones
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.Signature;
import java.security.cert.X509Certificate;
import java.util.Base64;
import org.json.JSONException;
import org.json.JSONObject;

// A document is {"payload": base64 of the JSON, "signature": base64}
public final class SignedList {
    static final int PAYLOAD_MAX = 160 * 1024;
    private static final String DOMAIN = "xid-list-v1";
    private static final long VERSION_MAX = (1L << 53) - 1;

    private SignedList() {}

    private static byte[] payload(JSONObject document) {
        String text = document.optString("payload");

        if (text.isEmpty() || text.length() > PAYLOAD_MAX / 3 * 4 + 4) return null;
        try {
            byte[] bytes = Base64.getDecoder().decode(text);

            return bytes.length <= PAYLOAD_MAX ? bytes : null;
        } catch (IllegalArgumentException e) {
            return null;
        }
    }

    private static JSONObject content(byte[] bytes) {
        try {
            return Frames.parse(new String(bytes, StandardCharsets.UTF_8));
        } catch (XidFailure e) {
            return null;
        }
    }

    // Who says to have signed it, not checked: only to know whose certificate to open it with
    static String issuer(JSONObject document) {
        byte[] bytes = payload(document);
        JSONObject content = bytes == null ? null : content(bytes);

        return content == null ? "" : content.optString("issuer");
    }

    // null: not a list signed by this computer
    public static JSONObject open(JSONObject document, X509Certificate computer) {
        byte[] bytes = payload(document);

        if (bytes == null) return null;
        try {
            Signature signature = Signature.getInstance("SHA256withECDSA");

            signature.initVerify(computer.getPublicKey());
            signature.update((DOMAIN + '\0').getBytes(StandardCharsets.UTF_8));
            signature.update(bytes);
            if (!signature.verify(Base64.getDecoder().decode(document.getString("signature")))) return null;

            JSONObject content = content(bytes);

            if (content == null || content.getInt("v") != 1) return null;
            if (!content.getString("issuer").equals(Certificates.keyId(computer.getPublicKey()))) return null;

            long version = content.getLong("version");

            content.getJSONObject("devices");
            content.getJSONObject("revoked");
            return version >= 0 && version <= VERSION_MAX ? content : null;
        } catch (GeneralSecurityException | JSONException | IllegalArgumentException e) {
            return null;
        }
    }
}
