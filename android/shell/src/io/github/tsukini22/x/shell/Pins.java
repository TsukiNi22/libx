// Certificate fingerprints and the connections that trust one pinned certificate only
package io.github.tsukini22.x.shell;

import android.net.Uri;
import android.net.http.SslCertificate;
import android.os.Build;
import android.os.Bundle;
import java.io.ByteArrayOutputStream;
import java.io.InputStream;
import java.net.InetSocketAddress;
import java.net.URL;
import java.security.MessageDigest;
import java.security.SecureRandom;
import java.security.cert.CertificateException;
import java.security.cert.X509Certificate;
import java.util.Locale;
import javax.net.ssl.HostnameVerifier;
import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLContext;
import javax.net.ssl.SSLSocket;
import javax.net.ssl.TrustManager;
import javax.net.ssl.X509TrustManager;

final class Pins {
    static final int TIMEOUT = 8000; // ms

    // Trusts ONLY the certificate whose sha256 is expected (empty expected: records it, trusts nothing)
    private static final class PinTrust implements X509TrustManager {
        private final String _expected;
        String seen = "";

        PinTrust(String expected) {this._expected = expected;}

        @Override
        public void checkClientTrusted(X509Certificate[] chain, String auth) throws CertificateException {
            throw new CertificateException("client auth not used");
        }

        @Override
        public void checkServerTrusted(X509Certificate[] chain, String auth) throws CertificateException {
            if (chain == null || chain.length == 0) throw new CertificateException("no certificate");
            this.seen = sha256(chain[0].getEncoded());
            if (this._expected.isEmpty() || !same(this.seen, this._expected)) throw new CertificateException("certificate not pinned");
        }

        @Override
        public X509Certificate[] getAcceptedIssuers() {return new X509Certificate[0];}
    }

    private Pins() {}

    static boolean same(String a, String b) {
        return !a.isEmpty() && MessageDigest.isEqual(a.getBytes(), b.getBytes());
    }

    static String hex(byte[] data) {
        StringBuilder out = new StringBuilder();

        for (byte b: data) out.append(String.format(Locale.ROOT, "%02x", b & 0xff));
        return out.toString();
    }

    static String sha256(byte[] data) {
        try {
            return hex(MessageDigest.getInstance("SHA-256").digest(data));
        } catch (Exception e) {
            return "";
        }
    }

    // "AB:CD:..", 8 bytes a line
    static String pretty(String hex) {
        StringBuilder out = new StringBuilder();

        for (int i = 0; i + 1 < hex.length(); i += 2) {
            if (out.length() > 0) out.append(i % 16 == 0 ? "\n" : ":");
            out.append(hex.substring(i, i + 2).toUpperCase(Locale.ROOT));
        }
        return out.toString();
    }

    // Fingerprint of the certificate given to a WebView (DER from the saved state below API 29)
    static String fingerprintOf(SslCertificate certificate) {
        if (certificate == null) return "";
        try {
            if (Build.VERSION.SDK_INT >= 29 && certificate.getX509Certificate() != null) return sha256(certificate.getX509Certificate().getEncoded());
            Bundle state = SslCertificate.saveState(certificate);
            byte[] der = state == null ? null : state.getByteArray("x509-certificate");
            return der == null ? "" : sha256(der);
        } catch (Exception e) {
            return "";
        }
    }

    // The fingerprint of the certificate shown by a host, nothing being sent to it (blocking)
    static String probe(String origin) throws Exception {
        Uri uri = Uri.parse(origin);
        PinTrust trust = new PinTrust("");
        SSLContext context = SSLContext.getInstance("TLS");
        String host = uri.getHost();

        context.init(null, new TrustManager[]{trust}, new SecureRandom());
        if (host.startsWith("[")) host = host.substring(1, host.length() - 1);
        try (SSLSocket socket = (SSLSocket) context.getSocketFactory().createSocket()) {
            socket.connect(new InetSocketAddress(host, uri.getPort()), TIMEOUT);
            socket.setSoTimeout(TIMEOUT);
            try {
                socket.startHandshake();
            } catch (Exception e) { /* refused by PinTrust on purpose: the certificate is recorded */ }
        }
        return trust.seen;
    }

    // fingerprint "": the certificates of the system decide (a public website)
    static HttpsURLConnection open(String url, String fingerprint, String userAgent) throws Exception {
        HttpsURLConnection connection = (HttpsURLConnection) new URL(url).openConnection();

        if (!fingerprint.isEmpty()) {
            SSLContext context = SSLContext.getInstance("TLS");
            context.init(null, new TrustManager[]{new PinTrust(fingerprint)}, new SecureRandom());
            connection.setSSLSocketFactory(context.getSocketFactory());
            // The pin replaces the name check: a host certificate is self-signed for its LAN / tailnet addresses
            HostnameVerifier any = (host, session) -> true;
            connection.setHostnameVerifier(any);
        }
        connection.setConnectTimeout(TIMEOUT);
        connection.setReadTimeout(TIMEOUT);
        connection.setUseCaches(false);
        connection.setRequestProperty("User-Agent", userAgent);
        return connection;
    }

    // A small answer, at most max bytes
    static String text(String url, String fingerprint, String userAgent, int max) throws Exception {
        HttpsURLConnection connection = open(url, fingerprint, userAgent);

        try {
            if (connection.getResponseCode() != 200) return "";
            try (InputStream in = connection.getInputStream()) {
                ByteArrayOutputStream out = new ByteArrayOutputStream();
                byte[] buffer = new byte[4096];
                for (int n; (n = in.read(buffer)) > 0;) {
                    out.write(buffer, 0, n);
                    if (out.size() > max) return "";
                }
                return new String(out.toByteArray(), "UTF-8").trim();
            }
        } finally {
            connection.disconnect();
        }
    }
}
