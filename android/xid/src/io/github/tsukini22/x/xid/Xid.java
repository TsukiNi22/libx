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
##  @file Xid.java

File Description:
##  What an application of the suite calls: identity, computers, pairing and sessions
\**************************************************************/

package io.github.tsukini22.x.xid;

import android.content.Context;
import android.content.Intent;
import android.os.Build;
import android.os.Bundle;
import java.io.File;
import java.io.IOException;
import java.security.GeneralSecurityException;
import java.util.ArrayList;
import java.util.Collection;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

public final class Xid {
    // HELD: xid gives the identity. CONSENT: start consent(). ALONE: no xid, the application pairs for itself
    public enum State { HELD, CONSENT, ALONE, REFUSED }

    public interface Listener {
        void answered(State state);
    }

    private final Context _context;
    private final String _app;

    // app: the name its server has on the computers ("xtty")
    public Xid(Context context, String app) {
        this._context = context.getApplicationContext();
        this._app = app;
    }

    // TLS 1.3 of Android
    public static boolean supported() {return Build.VERSION.SDK_INT >= 29;}

    private File replaced() {return new File(this._context.getFilesDir(), "xid-replaced.json");}

    private JSONArray pending() throws IOException, JSONException {
        String content = Files.read(this.replaced());

        return content.isEmpty() ? new JSONArray() : new JSONArray(content);
    }

    private void dropHeld() throws IOException, JSONException {
        Keys.release(this._context);
        Computers.forgetHeld(this._context);
    }

    // At each start and after each session: what was heard goes to xid, what xid knows comes back
    public void refresh(Listener listener) {
        try {
            Bundle news = new Bundle();
            List<JSONObject> lists = Computers.newer(this._context, new JSONObject());
            JSONArray sent = this.pending();

            news.putString(XidClient.LISTS, new JSONArray(lists).toString());
            news.putString(XidClient.REPLACED, sent.toString());
            if (XidClient.request(this._context, this._app, Keys.appKey(), news,
                (what, data) -> this.answered(what, data, sent.length(), listener))) return;
            this.dropHeld();
            listener.answered(State.ALONE);
        } catch (GeneralSecurityException | IOException | JSONException e) {
            listener.answered(State.REFUSED);
        }
    }

    private void answered(int what, Bundle data, int sent, Listener listener) {
        try {
            if (what != XidClient.ANSWER) {
                this.dropHeld();
                listener.answered(what == XidClient.CONSENT_NEEDED ? State.CONSENT : State.REFUSED);
                return;
            }

            boolean news = this.take(data, sent);

            // The keys just replaced are told at once
            if (news) this.refresh(listener);
            else listener.answered(State.HELD);
        } catch (GeneralSecurityException | IOException | JSONException e) {
            listener.answered(State.REFUSED);
        }
    }

    // True when a pairing of this application was just replaced by the one of xid
    private boolean take(Bundle data, int sent) throws GeneralSecurityException, IOException, JSONException {
        String device = data.getString(XidClient.DEVICE, "");

        if (!Keys.hold(this._context, this._app, data.getString(XidClient.CERTIFICATE, ""), device)) {
            throw new GeneralSecurityException("Not a certificate of this application");
        }

        JSONArray revoked = new JSONArray(data.getString(XidClient.REVOKED, "[]"));

        for (int i = 0; i < revoked.length(); ++i) Computers.revoke(this._context, revoked.getString(i));

        List<Computers.Replaced> replaced = Computers.holder(this._context, new JSONArray(data.getString(XidClient.COMPUTERS, "[]")), device);
        JSONArray pending = this.pending();
        JSONArray left = new JSONArray();

        for (int i = sent; i < pending.length(); ++i) left.put(pending.get(i));
        for (Computers.Replaced old : replaced) left.put(new JSONObject().put("old", old.old).put("computer", old.computer));
        Files.write(this.replaced(), left.toString());

        // No computer knows this phone by the key of this application any more
        boolean alone = false;

        for (Computers.Computer computer : Computers.load(this._context)) alone |= !computer.held;
        if (!alone && Keys.hasOwn(this._context)) Keys.forgetOwn(this._context, this._app);
        return !replaced.isEmpty();
    }

    // To start for a result, then consented()
    public Intent consent() throws GeneralSecurityException, IOException {return XidClient.consent(this._app, Keys.appKey());}

    public State consented(Intent result) {
        Bundle data = result == null ? null : result.getExtras();

        if (data == null) return State.REFUSED;
        try {
            this.take(data, 0);
            return State.HELD;
        } catch (GeneralSecurityException | IOException | JSONException e) {
            return State.REFUSED;
        }
    }

    // Those which give this application a right
    public List<Computers.Computer> computers() throws IOException, JSONException {
        List<Computers.Computer> computers = new ArrayList<>();

        for (Computers.Computer computer : Computers.load(this._context))
            if (computer.gives(this._app)) computers.add(computer);
        return computers;
    }

    // ALONE only: with xid, the xid application pairs. Blocks while the user of the computer is asked
    public Computers.Computer pair(Codes.Target target, Collection<String> wanted) throws XidFailure {
        Computers.Computer computer = Pairing.pair(this._context, target, wanted);

        try {
            if (!Computers.add(this._context, computer)) throw new XidFailure(XidFailure.Why.FORBIDDEN);
        } catch (IOException | JSONException e) {
            throw new XidFailure(XidFailure.Why.PROTOCOL);
        }
        return computer;
    }

    // host and port: of the server of this application on that computer. Blocks
    public Session connect(String computer, String host, int port, int timeout) throws XidFailure {
        return Session.connect(this._context, this._app, computer, host, port, timeout);
    }
}
