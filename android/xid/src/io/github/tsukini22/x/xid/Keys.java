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
##  @file Keys.java

File Description:
##  The keys of an application in its Keystore, and the certificates it shows
\**************************************************************/

package io.github.tsukini22.x.xid;

import android.content.Context;
import android.os.Build;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import java.io.ByteArrayInputStream;
import java.io.File;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.KeyPairGenerator;
import java.security.KeyStore;
import java.security.PrivateKey;
import java.security.ProviderException;
import java.security.PublicKey;
import java.security.Signature;
import java.security.cert.Certificate;
import java.security.cert.CertificateFactory;
import java.security.cert.X509Certificate;
import java.security.spec.ECGenParameterSpec;
import java.util.ArrayList;
import java.util.List;

/*
 * Two identities. Own: this application holds the device key and pairs for itself. Held: xid holds the device key of
 * the phone and signed a certificate for the key of this application. In both, the key of TLS never leaves it
 */
public final class Keys {
    private static final String STORE = "AndroidKeyStore";
    private static final String DEVICE = "xid-device"; // own identity only: signs, never leaves the Keystore
    private static final String APP = "xid-app"; // what this application shows in TLS
    private static final long RENEW_DAYS = Certificates.APP_DAYS / 3;

    // The certificates of a phone and of this application on it, and the key of the latter
    public static final class Identity {
        public final String id;
        public final String certificate; // PEM of the device
        public final X509Certificate[] chain;
        final PrivateKey key;

        private Identity(String id, String certificate, X509Certificate[] chain, PrivateKey key) {
            this.id = id;
            this.certificate = certificate;
            this.chain = chain;
            this.key = key;
        }
    }

    private Keys() {}

    private static File device(Context context) {return new File(context.getFilesDir(), "xid-device.pem");}

    private static File app(Context context, String app) {return new File(context.getFilesDir(), "xid-app-" + app + ".pem");}

    private static File holder(Context context) {return new File(context.getFilesDir(), "xid-holder.pem");}

    private static KeyStore store() throws GeneralSecurityException, IOException {
        KeyStore store = KeyStore.getInstance(STORE);

        store.load(null);
        return store;
    }

    private static void generate(String alias, boolean strongBox) throws GeneralSecurityException {
        KeyPairGenerator generator = KeyPairGenerator.getInstance(KeyProperties.KEY_ALGORITHM_EC, STORE);
        KeyGenParameterSpec.Builder spec = new KeyGenParameterSpec.Builder(alias, KeyProperties.PURPOSE_SIGN)
            .setAlgorithmParameterSpec(new ECGenParameterSpec("secp256r1"))
            .setDigests(KeyProperties.DIGEST_NONE, KeyProperties.DIGEST_SHA256); // NONE: TLS

        if (Build.VERSION.SDK_INT >= 28) spec.setIsStrongBoxBacked(strongBox);
        generator.initialize(spec.build());
        generator.generateKeyPair();
    }

    // StrongBox when the phone has one which takes such a key
    private static void generate(String alias) throws GeneralSecurityException {
        try {
            generate(alias, true);
        } catch (ProviderException | GeneralSecurityException e) {
            generate(alias, false);
        }
    }

    private static PublicKey existing(String alias) throws GeneralSecurityException, IOException {
        if (!store().containsAlias(alias)) generate(alias);
        return store().getCertificate(alias).getPublicKey();
    }

    private static PrivateKey privateKey(String alias) throws GeneralSecurityException, IOException {
        return (PrivateKey) store().getKey(alias, null);
    }

    // What xid is asked to sign a certificate for
    public static PublicKey appKey() throws GeneralSecurityException, IOException {return existing(APP);}

    // By the device key of the own identity
    public static byte[] sign(byte[] data) throws GeneralSecurityException {
        try {
            Signature signature = Signature.getInstance("SHA256withECDSA");

            signature.initSign(privateKey(DEVICE));
            signature.update(data);
            return signature.sign();
        } catch (IOException e) {
            throw new GeneralSecurityException(e);
        }
    }

    private static boolean usable(String pem, PublicKey subject) throws GeneralSecurityException {
        if (pem.isEmpty()) return false;

        X509Certificate certificate = Chains.read(pem);
        long left = certificate.getNotAfter().getTime() - System.currentTimeMillis();

        return left > RENEW_DAYS * 86_400_000L && certificate.getPublicKey().equals(subject);
    }

    // Made at the first call, its certificate for `name` renewed here
    public static synchronized Identity own(Context context, String name) throws GeneralSecurityException, IOException {
        String device = Files.read(device(context));

        // Never a new key over a certificate: every computer paired with this one would be lost without a word
        if (!device.isEmpty() && !store().containsAlias(DEVICE)) throw new IOException("The key of this phone is gone: clear the data of the application");

        PublicKey key = existing(DEVICE);

        if (device.isEmpty()) {
            device = Certificates.pem(Certificates.issue(key, key, Keys::sign, null, System.currentTimeMillis()));
            Files.write(device(context), device);
        }

        PublicKey subject = existing(APP);
        String certificate = Files.read(app(context, name));

        if (!usable(certificate, subject)) {
            certificate = Certificates.pem(Certificates.issue(subject, key, Keys::sign, name, System.currentTimeMillis()));
            Files.write(app(context, name), certificate);
        }

        X509Certificate[] chain = {Chains.read(certificate), Chains.read(device)};
        String id = Chains.deviceId(chain[1]);

        if (id == null || !id.equals(Certificates.keyId(key))) throw new IOException("The certificate of this phone is not the one of its key");
        return new Identity(id, device, chain, privateKey(APP));
    }

    static boolean hasOwn(Context context) {return device(context).exists();}

    // Once no computer knows this phone by its own key any more
    static synchronized void forgetOwn(Context context, String name) throws GeneralSecurityException, IOException {
        if (store().containsAlias(DEVICE)) store().deleteEntry(DEVICE);
        app(context, name).delete();
        device(context).delete();
    }

    private static X509Certificate[] chain(String pem) throws GeneralSecurityException {
        List<X509Certificate> chain = new ArrayList<>();
        ByteArrayInputStream stream = new ByteArrayInputStream(pem.getBytes(StandardCharsets.US_ASCII));

        for (Certificate certificate : CertificateFactory.getInstance("X.509").generateCertificates(stream)) chain.add((X509Certificate) certificate);
        return chain.toArray(new X509Certificate[0]);
    }

    // What xid answered, kept only when it is a certificate of the phone for the key of this application
    static synchronized boolean hold(Context context, String name, String pem, String id) throws GeneralSecurityException, IOException {
        X509Certificate[] chain = chain(pem);

        if (!id.equals(Chains.appDevice(chain, name)) || !chain[0].getPublicKey().equals(existing(APP))) return false;
        Files.write(holder(context), pem);
        return true;
    }

    static synchronized void release(Context context) {holder(context).delete();}

    // null: xid gave none, or it expired
    public static synchronized Identity held(Context context, String name) throws GeneralSecurityException, IOException {
        String pem = Files.read(holder(context));

        if (pem.isEmpty()) return null;

        X509Certificate[] chain = chain(pem);
        String id = Chains.appDevice(chain, name);

        return id == null ? null : new Identity(id, Certificates.pem(chain[1].getEncoded()), chain, privateKey(APP));
    }
}
