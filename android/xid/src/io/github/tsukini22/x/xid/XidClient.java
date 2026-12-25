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
##  @file XidClient.java

File Description:
##  The service of the xid application, which holds the identity of the phone
\**************************************************************/

package io.github.tsukini22.x.xid;

import android.content.ComponentName;
import android.content.Context;
import android.content.Intent;
import android.content.ServiceConnection;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.content.pm.SigningInfo;
import android.os.Bundle;
import android.os.Handler;
import android.os.IBinder;
import android.os.Looper;
import android.os.Message;
import android.os.Messenger;
import android.os.RemoteException;
import java.security.GeneralSecurityException;
import java.security.PublicKey;

/*
 * The application keeps its own key in its Keystore and sends the public half. An application uses Xid, which does
 * all this; the constants are shared with the service
 */
public final class XidClient {
    public static final String PACKAGE = "io.github.tsukini22.xid";
    // The certificate which signs the published xid: an application of another signer under this name is not asked
    public static final String DIGEST = "8099a1a72d94131ad62e16e90d42305f4c78a75adf0135d0e401902366f84a3b";
    public static final int REQUEST = 1;
    public static final int ANSWER = 2;
    public static final int CONSENT_NEEDED = 3;
    public static final int REFUSED = 4;
    public static final String APP = "app"; // name of the application asking
    public static final String KEY = "key"; // its public key, SubjectPublicKeyInfo
    public static final String LISTS = "lists"; // question: JSON array, the signed lists the application heard
    public static final String REPLACED = "replaced"; // question: JSON array {"old", "computer"}
    public static final String CERTIFICATE = "certificate"; // answer: PEM, the one of the key then the one of the phone
    public static final String DEVICE = "device"; // answer: id of the phone
    public static final String COMPUTERS = "computers"; // answer: JSON array, those which give this application a right
    public static final String REVOKED = "revoked"; // answer: JSON array, ids of the computers revoked on this phone

    public interface Listener {
        void answered(int what, Bundle data);
    }

    private XidClient() {}

    // false: no xid on this phone, or not the published one
    public static boolean installed(Context context) {
        try {
            PackageInfo info = context.getPackageManager().getPackageInfo(PACKAGE, PackageManager.GET_SIGNING_CERTIFICATES);
            SigningInfo signing = info.signingInfo;

            if (signing == null || signing.hasMultipleSigners()) return false;

            Signature[] signers = signing.getApkContentsSigners();

            return signers.length == 1 && Certificates.hex(Certificates.sha256(signers[0].toByteArray())).equals(DIGEST);
        } catch (PackageManager.NameNotFoundException | GeneralSecurityException e) {
            return false;
        }
    }

    private static Bundle extras(String app, PublicKey key) {
        Bundle data = new Bundle();

        data.putString(APP, app);
        data.putByteArray(KEY, key.getEncoded());
        return data;
    }

    // To start for a result when the answer is CONSENT_NEEDED: the result holds what ANSWER holds
    static Intent consent(String app, PublicKey key) {
        return new Intent().setClassName(PACKAGE, PACKAGE + ".GrantActivity").putExtras(extras(app, key));
    }

    // Answered on the main thread; false: not asked, xid is not installed
    static boolean request(Context context, String app, PublicKey key, Bundle news, Listener listener) {
        if (!installed(context)) return false;

        Context holder = context.getApplicationContext();
        Bundle question = extras(app, key);
        ServiceConnection connection = new ServiceConnection() {
            @Override
            public void onServiceConnected(ComponentName name, IBinder binder) {
                ServiceConnection self = this;
                Messenger reply = new Messenger(new Handler(Looper.getMainLooper(), answer -> {
                    holder.unbindService(self);
                    listener.answered(answer.what, answer.getData());
                    return true;
                }));
                Message request = Message.obtain(null, REQUEST);

                request.replyTo = reply;
                request.setData(question);
                try {
                    new Messenger(binder).send(request);
                } catch (RemoteException e) {
                    holder.unbindService(self);
                    listener.answered(REFUSED, new Bundle());
                }
            }

            @Override
            public void onServiceDisconnected(ComponentName name) { /* Nothing */ }
        };

        question.putAll(news);
        return holder.bindService(new Intent().setClassName(PACKAGE, PACKAGE + ".HolderService"), connection, Context.BIND_AUTO_CREATE);
    }
}
