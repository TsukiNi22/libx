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
##  @file Pairing.java

File Description:
##  The phone side of a pairing, as x::xid::pair of libx does it
\**************************************************************/

package io.github.tsukini22.x.xid;

import android.content.Context;
import android.os.Build;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.security.cert.X509Certificate;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Base64;
import java.util.Collection;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import javax.crypto.Mac;
import javax.crypto.spec.SecretKeySpec;
import javax.net.ssl.SSLSocket;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

public final class Pairing {
    private static final String APP = "xid"; // the application a pairing is made by, on both sides
    private static final String DOMAIN = "xid-pair-v1";
    private static final int VERSION = 1;
    private static final int LIMIT = 32768; // bytes, before the computer proved the code
    private static final int PEER_TIME = 10_000; // ms
    private static final int APPROVAL_TIME = 120_000; // ms: the user of the computer is asked

    private Pairing() {}

    private static XidFailure protocol() {return new XidFailure(XidFailure.Why.PROTOCOL);}

    private static void send(SSLSocket socket, Map<String, Object> message) throws IOException {
        Frames.send(socket.getOutputStream(), new JSONObject(message));
    }

    private static JSONObject receive(SSLSocket socket, int limit, int timeout) throws IOException, XidFailure {
        JSONObject message = Frames.receive(socket, limit, timeout);
        String why = message.optString("error");

        if (why.isEmpty()) return message;
        if (why.equals("wrong code")) throw new XidFailure(XidFailure.Why.WRONG_CODE);
        if (why.equals("refused")) throw new XidFailure(XidFailure.Why.REFUSED);
        if (why.equals("closed")) throw new XidFailure(XidFailure.Why.CLOSED);
        throw protocol();
    }

    private static byte[] unhex(String text) throws XidFailure {
        if (!text.matches("([0-9a-f]{2})*")) throw protocol();

        byte[] bytes = new byte[text.length() / 2];

        for (int i = 0; i < bytes.length; ++i) bytes[i] = (byte) Integer.parseInt(text.substring(2 * i, 2 * i + 2), 16);
        return bytes;
    }

    private static byte[] said(String data) {
        return (DOMAIN + '\0' + data).getBytes(StandardCharsets.UTF_8);
    }

    private static String proof(byte[] key, String side, String transcript) throws GeneralSecurityException {
        Mac mac = Mac.getInstance("HmacSHA256");

        mac.init(new SecretKeySpec(key, "HmacSHA256"));
        return Certificates.hex(mac.doFinal(said(side + '\0' + transcript)));
    }

    // wanted: the rights asked for, its user unticks what they do not give. Blocks while they are asked
    public static Computers.Computer pair(Context context, Codes.Target target, Collection<String> wanted) throws XidFailure {
        boolean typed = Codes.typed(target.code);

        if (!typed && !Codes.secret(target.code)) throw new XidFailure(XidFailure.Why.NOT_CODE);
        if (!Pake.available()) throw new XidFailure(XidFailure.Why.NO_NATIVE);
        try {
            Keys.Identity identity = Keys.own(context, APP);

            try (SSLSocket socket = Tls.connect(identity, APP, target.host, target.port, PEER_TIME)) {
                java.security.cert.Certificate[] shown = socket.getSession().getPeerCertificates();

                if (shown.length != 2) throw protocol();

                X509Certificate[] chain = {(X509Certificate) shown[0], (X509Certificate) shown[1]};
                String computer = Chains.appDevice(chain, APP);

                if (computer == null || computer.equals(identity.id)) throw protocol();
                if (!target.id.isEmpty() && !target.id.equals(computer)) throw new XidFailure(XidFailure.Why.OTHER_COMPUTER);
                return exchange(socket, identity, target, chain, computer, new ArrayList<>(wanted));
            }
        } catch (IOException e) {
            throw new XidFailure(XidFailure.Why.UNREACHABLE);
        } catch (GeneralSecurityException | JSONException | IllegalArgumentException e) {
            throw protocol();
        }
    }

    private static Computers.Computer exchange(SSLSocket socket, Keys.Identity identity, Codes.Target target,
        X509Certificate[] chain, String computer, List<String> wanted)
        throws GeneralSecurityException, IOException, JSONException, XidFailure {
        boolean typed = Codes.typed(target.code);
        String certificate = Certificates.hex(Certificates.sha256(chain[0].getEncoded()));
        byte[] random = new byte[32];
        Map<String, Object> hello = new LinkedHashMap<>();

        new SecureRandom().nextBytes(random);
        hello.put("v", Arrays.asList(VERSION));
        hello.put("nonce", Certificates.hex(random));
        hello.put("cert", identity.certificate);
        hello.put("name", Build.MODEL);
        hello.put("want", wanted);

        String binding = Canonical.text(Arrays.asList(DOMAIN, "typed", certificate, VERSION, hello));

        try (Pake pake = typed ? new Pake(target.code, binding.getBytes(StandardCharsets.UTF_8), identity.id, computer) : null) {
            if (typed) {
                byte[] first = pake.start();

                if (first == null) throw protocol();
                hello.put("pake", Base64.getEncoder().encodeToString(first));
            }
            send(socket, hello);

            JSONObject challenge = receive(socket, LIMIT, PEER_TIME);
            String nonce = challenge.getString("nonce");
            String salt = challenge.getString("salt");

            if (challenge.getInt("v") != VERSION || nonce.length() != 64 || salt.length() != 32) throw protocol();

            String transcript = Canonical.text(Arrays.asList(certificate, nonce, salt, VERSION, hello));
            Map<String, Object> answer = new LinkedHashMap<>();
            byte[] key;

            if (typed) {
                byte[] confirmation = pake.finish(Base64.getDecoder().decode(challenge.getString("pake")));

                if (confirmation == null) throw new XidFailure(XidFailure.Why.WRONG_CODE);
                key = pake.key();
                answer.put("proof", Base64.getEncoder().encodeToString(confirmation));
            } else {
                key = Pake.argon2id(target.code.getBytes(StandardCharsets.UTF_8), unhex(salt));
                if (key == null) throw protocol();
                answer.put("proof", proof(key, "device", transcript));
            }
            answer.put("signature", Certificates.hex(Keys.sign(said(transcript))));
            send(socket, answer);

            JSONObject welcome = receive(socket, Frames.MAX, APPROVAL_TIME);
            byte[] proven = proof(key, "host", transcript).getBytes(StandardCharsets.US_ASCII);

            Arrays.fill(key, (byte) 0);
            if (!MessageDigest.isEqual(proven, welcome.getString("proof").getBytes(StandardCharsets.US_ASCII))) throw protocol();
            return paired(welcome, identity, target, chain[1], computer);
        }
    }

    // The signature of the computer first, then what it gives this phone
    private static Computers.Computer paired(JSONObject welcome, Keys.Identity identity, Codes.Target target,
        X509Certificate device, String computer) throws GeneralSecurityException, JSONException, XidFailure {
        JSONObject document = welcome.getJSONObject("list");
        JSONObject content = SignedList.open(document, device);

        if (content == null) throw protocol();
        if (content.getJSONObject("revoked").has(identity.id)) throw new XidFailure(XidFailure.Why.REVOKED);

        JSONArray scopes = content.getJSONObject("devices").getJSONObject(identity.id).getJSONArray("scopes");
        List<String> rights = new ArrayList<>();

        for (int i = 0; i < scopes.length(); ++i) rights.add(scopes.getString(i));

        Computers.Computer paired = new Computers.Computer(computer, welcome.optString("name"), target.host, target.port,
            Certificates.pem(device.getEncoded()), rights, System.currentTimeMillis(), identity.id);

        paired.version = content.getLong("version");
        paired.list = document;
        return paired;
    }
}
