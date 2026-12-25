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
##  @file Tls.java

File Description:
##  TLS 1.3 with a computer, each side showing the certificate of its device
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.io.IOException;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.security.GeneralSecurityException;
import java.security.Principal;
import java.security.PrivateKey;
import java.security.cert.CertificateException;
import java.security.cert.X509Certificate;
import javax.net.ssl.KeyManager;
import javax.net.ssl.SSLContext;
import javax.net.ssl.SSLEngine;
import javax.net.ssl.SSLSocket;
import javax.net.ssl.TrustManager;
import javax.net.ssl.X509ExtendedKeyManager;
import javax.net.ssl.X509TrustManager;

final class Tls {
    private static final String ALIAS = "xid";

    private Tls() {}

    // Only a computer of xid, in this application: which one is checked by the caller, before anything is sent
    private static final class Computer implements X509TrustManager {
        private final String _app;

        private Computer(String app) {this._app = app;}

        @Override
        public void checkServerTrusted(X509Certificate[] chain, String type) throws CertificateException {
            if (Chains.appDevice(chain, this._app) == null) throw new CertificateException("This is not a computer of xid");
        }

        @Override
        public void checkClientTrusted(X509Certificate[] chain, String type) throws CertificateException {
            throw new CertificateException("No client here");
        }

        @Override
        public X509Certificate[] getAcceptedIssuers() {return new X509Certificate[0];}
    }

    private static final class Phone extends X509ExtendedKeyManager {
        private final Keys.Identity _identity;

        private Phone(Keys.Identity identity) {this._identity = identity;}

        @Override
        public String chooseClientAlias(String[] types, Principal[] issuers, Socket socket) {return ALIAS;}

        @Override
        public String chooseEngineClientAlias(String[] types, Principal[] issuers, SSLEngine engine) {return ALIAS;}

        @Override
        public String[] getClientAliases(String type, Principal[] issuers) {return new String[] {ALIAS};}

        @Override
        public X509Certificate[] getCertificateChain(String alias) {return this._identity.chain.clone();}

        @Override
        public PrivateKey getPrivateKey(String alias) {return this._identity.key;}

        @Override
        public String chooseServerAlias(String type, Principal[] issuers, Socket socket) {return null;}

        @Override
        public String[] getServerAliases(String type, Principal[] issuers) {return null;}
    }

    static SSLSocket connect(Keys.Identity identity, String app, String host, int port, int timeout)
        throws GeneralSecurityException, IOException {
        SSLContext context = SSLContext.getInstance("TLSv1.3");

        context.init(new KeyManager[] {new Phone(identity)}, new TrustManager[] {new Computer(app)}, null);

        SSLSocket socket = (SSLSocket) context.getSocketFactory().createSocket();

        try {
            socket.setEnabledProtocols(new String[] {"TLSv1.3"});
            socket.connect(new InetSocketAddress(host, port), timeout);
            socket.setSoTimeout(timeout);
            socket.startHandshake();
            return socket;
        } catch (IOException e) {
            socket.close();
            throw e;
        }
    }
}
