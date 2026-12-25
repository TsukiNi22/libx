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
##  @file Certificates.java

File Description:
##  The two certificates of xid, written as the computers read them
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.MessageDigest;
import java.security.PublicKey;
import java.security.SecureRandom;
import java.text.SimpleDateFormat;
import java.util.Arrays;
import java.util.Base64;
import java.util.Calendar;
import java.util.Date;
import java.util.GregorianCalendar;
import java.util.Locale;
import java.util.TimeZone;

public final class Certificates {
    public static final int DEVICE_DAYS = 20 * 365;
    public static final int APP_DAYS = 30;
    public static final String APP_URI = "xid:app:";

    private static final String ECDSA_SHA256 = "1.2.840.10045.4.3.2";
    private static final long DAY = 86_400_000L;

    public interface Signer {
        byte[] sign(byte[] data) throws GeneralSecurityException;
    }

    private Certificates() {}

    public static String hex(byte[] bytes) {
        StringBuilder text = new StringBuilder(bytes.length * 2);

        for (byte b : bytes) text.append(Character.forDigit((b >> 4) & 0xf, 16)).append(Character.forDigit(b & 0xf, 16));
        return text.toString();
    }

    public static byte[] sha256(byte[] data) throws GeneralSecurityException {return MessageDigest.getInstance("SHA-256").digest(data);}

    // The id of a device: SHA-256 of its public key
    public static String keyId(PublicKey key) throws GeneralSecurityException {return hex(sha256(key.getEncoded()));}

    public static String pem(byte[] certificate) {
        String body = Base64.getMimeEncoder(64, new byte[] {'\n'}).encodeToString(certificate);

        return "-----BEGIN CERTIFICATE-----\n" + body + "\n-----END CERTIFICATE-----\n";
    }

    // SHA-1 of the point of a P-256 key, the last 65 bytes of its SubjectPublicKeyInfo
    private static byte[] identifier(PublicKey key) throws GeneralSecurityException {
        byte[] info = key.getEncoded();

        return MessageDigest.getInstance("SHA-1").digest(Arrays.copyOfRange(info, info.length - 65, info.length));
    }

    private static byte[] extension(String oid, boolean critical, byte[] value) {
        if (critical) return Der.sequence(Der.oid(oid), Der.truth(), Der.octets(value));
        return Der.sequence(Der.oid(oid), Der.octets(value));
    }

    private static byte[] name(String common) {
        return Der.sequence(Der.tag(0x31, Der.sequence(Der.oid("2.5.4.3"), Der.utf8(common))));
    }

    private static byte[] time(long millis) {
        Calendar calendar = new GregorianCalendar(TimeZone.getTimeZone("UTC"), Locale.ROOT);

        calendar.setTimeInMillis(millis);

        boolean far = calendar.get(Calendar.YEAR) >= 2050;
        SimpleDateFormat format = new SimpleDateFormat(far ? "yyyyMMddHHmmss'Z'" : "yyMMddHHmmss'Z'", Locale.ROOT);

        format.setTimeZone(TimeZone.getTimeZone("UTC"));
        return Der.tag(far ? 0x18 : 0x17, format.format(new Date(millis)).getBytes(StandardCharsets.US_ASCII));
    }

    // app null: the certificate of the device itself (subject is issuer)
    public static byte[] issue(PublicKey subject, PublicKey issuer, Signer signer, String app, long now) throws GeneralSecurityException {
        String issued = "xid " + keyId(issuer).substring(0, 32);
        byte[] algorithm = Der.sequence(Der.oid(ECDSA_SHA256));
        byte[] extensions = Der.join(
            extension("2.5.29.19", true, app == null ? Der.sequence(Der.truth(), Der.integer(BigInteger.ZERO)) : Der.sequence()),
            extension("2.5.29.15", true, app == null ? Der.bits(2, new byte[] {(byte) 0x84}) : Der.bits(7, new byte[] {(byte) 0x80})),
            extension("2.5.29.14", false, Der.octets(identifier(subject))),
            extension("2.5.29.35", false, Der.sequence(Der.tag(0x80, identifier(issuer)))));

        if (app != null) {
            extensions = Der.join(extensions,
                extension("2.5.29.17", false, Der.sequence(Der.tag(0x86, (APP_URI + app).getBytes(StandardCharsets.US_ASCII)))),
                extension("2.5.29.37", false, Der.sequence(Der.oid("1.3.6.1.5.5.7.3.2"), Der.oid("1.3.6.1.5.5.7.3.1"))));
        }

        byte[] body = Der.sequence(
            Der.tag(0xa0, Der.integer(BigInteger.valueOf(2))),
            Der.integer(new BigInteger(127, new SecureRandom()).add(BigInteger.ONE)),
            algorithm,
            name(issued),
            Der.sequence(time(now - DAY), time(now + DAY * (app == null ? DEVICE_DAYS : APP_DAYS))),
            name(app == null ? issued : "xid app " + app),
            subject.getEncoded(),
            Der.tag(0xa3, Der.sequence(extensions)));

        return Der.sequence(body, algorithm, Der.bits(0, signer.sign(body)));
    }
}
