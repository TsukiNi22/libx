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
##  @file Chains.java

File Description:
##  Who is behind the certificates a computer shows
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.io.ByteArrayInputStream;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.PublicKey;
import java.security.cert.CertificateFactory;
import java.security.cert.X509Certificate;
import java.security.interfaces.ECPublicKey;
import java.util.Collection;
import java.util.List;

public final class Chains {
    private static final BigInteger P256_ORDER = new BigInteger("ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551", 16);

    private Chains() {}

    public static X509Certificate read(String pem) throws GeneralSecurityException {
        CertificateFactory factory = CertificateFactory.getInstance("X.509");

        return (X509Certificate) factory.generateCertificate(new ByteArrayInputStream(pem.getBytes(StandardCharsets.US_ASCII)));
    }

    public static boolean p256(PublicKey key) {
        return key instanceof ECPublicKey && ((ECPublicKey) key).getParams().getOrder().equals(P256_ORDER);
    }

    // null: not the certificate of a device
    public static String deviceId(X509Certificate certificate) {
        PublicKey key = certificate.getPublicKey();

        if (!p256(key) || certificate.getBasicConstraints() != 0) return null;
        try {
            certificate.verify(key);
            return Certificates.keyId(key);
        } catch (GeneralSecurityException e) {
            return null;
        }
    }

    // null unless the chain is a certificate of this application, in its dates, signed by the device which follows it
    public static String appDevice(X509Certificate[] chain, String app) {
        if (chain == null || chain.length != 2) return null;

        String id = deviceId(chain[1]);

        if (id == null || chain[0].getBasicConstraints() != -1) return null;
        try {
            chain[0].checkValidity();
            chain[0].verify(chain[1].getPublicKey());

            Collection<List<?>> names = chain[0].getSubjectAlternativeNames();
            int found = 0;
            String named = "";

            if (names == null) return null;
            for (List<?> name : names) {
                if ((Integer) name.get(0) != 6 || !((String) name.get(1)).startsWith(Certificates.APP_URI)) continue;
                named = ((String) name.get(1)).substring(Certificates.APP_URI.length());
                ++found;
            }
            return found == 1 && named.equals(app) ? id : null;
        } catch (GeneralSecurityException e) {
            return null;
        }
    }
}
