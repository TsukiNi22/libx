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
##  @file Session.java

File Description:
##  A session with the server of an application on a computer, as x::xid::connect of libx does it
\**************************************************************/

package io.github.tsukini22.x.xid;

import android.content.Context;
import java.io.Closeable;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import javax.net.ssl.SSLException;
import javax.net.ssl.SSLSocket;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/*
 * connect() proves both sides and exchanges the signed lists, which refresh the rights of this phone. Then the
 * application asks for a right and speaks its own protocol on the streams. Blocks: never on the thread of the screen
 */
public final class Session implements Closeable {
    private static final int BATCH_MAX = 250000; // bytes of lists in one message
    private static final int BATCH_COUNT = 64; // messages of lists

    private final SSLSocket _socket;
    private final int _timeout;

    private Session(SSLSocket socket, int timeout) {
        this._socket = socket;
        this._timeout = timeout;
    }

    private static void sendLists(SSLSocket socket, List<JSONObject> lists) throws IOException, JSONException {
        JSONArray batch = new JSONArray();
        int size = 0;

        for (JSONObject list : lists) {
            int added = list.toString().length() + 1;

            if (batch.length() != 0 && size + added > BATCH_MAX) {
                Frames.send(socket.getOutputStream(), new JSONObject().put("lists", batch).put("more", true));
                batch = new JSONArray();
                size = 0;
            }
            batch.put(list);
            size += added;
        }
        Frames.send(socket.getOutputStream(), new JSONObject().put("lists", batch));
    }

    private static XidFailure refusal(Context context, String app, String computer, JSONObject message) throws IOException, JSONException {
        // Over TLS with the computer itself: it says this when the phone has no right in this application
        if (!message.optString("error").equals("device revoked")) return new XidFailure(XidFailure.Why.REFUSED);
        Computers.lose(context, computer, app);
        return new XidFailure(XidFailure.Why.NO_RIGHT);
    }

    private static void takeLists(Context context, String app, String computer, SSLSocket socket, int timeout)
        throws GeneralSecurityException, IOException, JSONException, XidFailure {
        for (int count = 0; count < BATCH_COUNT; ++count) {
            JSONObject message = Frames.receive(socket, Frames.MAX, timeout);

            if (message.has("error")) throw refusal(context, app, computer, message);

            JSONArray lists = message.optJSONArray("lists");

            if (lists == null) throw new XidFailure(XidFailure.Why.PROTOCOL);
            for (int i = 0; i < lists.length(); ++i) {
                JSONObject list = lists.optJSONObject(i);

                if (list != null) Computers.heard(context, list);
            }
            if (!message.has("more")) return;
        }
        throw new XidFailure(XidFailure.Why.PROTOCOL);
    }

    private static void exchange(Context context, String app, String computer, SSLSocket socket, int timeout)
        throws GeneralSecurityException, IOException, JSONException, XidFailure {
        Frames.send(socket.getOutputStream(), new JSONObject().put("versions", Computers.versions(context)));

        JSONObject answer = Frames.receive(socket, Frames.MAX, timeout);

        if (answer.has("error")) throw refusal(context, app, computer, answer);

        JSONObject theirs = answer.optJSONObject("versions");

        if (theirs == null) throw new XidFailure(XidFailure.Why.PROTOCOL);
        sendLists(socket, Computers.newer(context, theirs));
        takeLists(context, app, computer, socket, timeout);
    }

    // host and port: of the server of the application, not of the pairing
    static Session connect(Context context, String app, String computer, String host, int port, int timeout) throws XidFailure {
        SSLSocket socket = null;
        boolean opened = false;

        try {
            Computers.Computer known = Computers.find(context, computer);

            if (known == null) throw new XidFailure(XidFailure.Why.NOT_PAIRED);

            Keys.Identity identity = known.held ? Keys.held(context, app) : Keys.own(context, app);

            if (identity == null) throw new XidFailure(XidFailure.Why.RENEW);
            if (!identity.id.equals(known.self)) throw new XidFailure(XidFailure.Why.NOT_PAIRED);
            socket = Tls.connect(identity, app, host, port, timeout);

            java.security.cert.Certificate[] shown = socket.getSession().getPeerCertificates();

            if (shown.length != 2) throw new XidFailure(XidFailure.Why.OTHER);

            java.security.cert.X509Certificate[] chain = {
                (java.security.cert.X509Certificate) shown[0], (java.security.cert.X509Certificate) shown[1]};

            if (!computer.equals(Chains.appDevice(chain, app))) throw new XidFailure(XidFailure.Why.OTHER);
            exchange(context, app, computer, socket, timeout);
            if (Computers.find(context, computer).refused) throw new XidFailure(XidFailure.Why.REVOKED);
            opened = true;
            return new Session(socket, timeout);
        } catch (SSLException e) {
            throw new XidFailure(socket == null ? XidFailure.Why.OTHER : XidFailure.Why.REFUSED);
        } catch (IOException e) {
            throw new XidFailure(socket == null ? XidFailure.Why.UNREACHABLE : XidFailure.Why.REFUSED);
        } catch (GeneralSecurityException | JSONException e) {
            throw new XidFailure(XidFailure.Why.PROTOCOL);
        } finally {
            if (!opened && socket != null) {
                try {
                    socket.close();
                } catch (IOException e) {
                    // Already failing
                }
            }
        }
    }

    // right: the short name ("view"), asked before each thing which needs one
    public boolean ask(String right) throws XidFailure {
        try {
            Frames.send(this._socket.getOutputStream(), new JSONObject().put("right", right));

            JSONObject answer = Frames.receive(this._socket, Frames.MAX, this._timeout);

            if (answer.has("error")) throw new XidFailure(XidFailure.Why.REVOKED);
            return answer.optBoolean("done");
        } catch (IOException | JSONException e) {
            throw new XidFailure(XidFailure.Why.UNREACHABLE);
        }
    }

    // A message of the application, read by x::xid::Connection::receive on the computer. One thread may send while another
    // one receives
    public void send(JSONObject message) throws XidFailure {
        if (message.toString().getBytes(StandardCharsets.UTF_8).length > Frames.MAX) throw new XidFailure(XidFailure.Why.PROTOCOL);
        try {
            Frames.send(this._socket.getOutputStream(), message);
        } catch (IOException e) {
            this.drop();
            throw new XidFailure(XidFailure.Why.UNREACHABLE);
        }
    }

    // A received message as x.xid.Delivery reads it
    public static Map<String, Object> fields(JSONObject message) {
        Map<String, Object> fields = new HashMap<>();

        for (Iterator<String> keys = message.keys(); keys.hasNext();) {
            String key = keys.next();

            fields.put(key, message.opt(key));
        }
        return fields;
    }

    // timeout in milliseconds, 0: without end. A failure closes the session: a message cut by the timeout cannot be
    // read again
    public JSONObject receive(int timeout) throws XidFailure {
        try {
            return Frames.receive(this._socket, Frames.MAX, timeout);
        } catch (IOException e) {
            this.drop();
            throw new XidFailure(XidFailure.Why.UNREACHABLE);
        } catch (XidFailure e) {
            this.drop();
            throw e;
        }
    }

    private void drop() {
        try {
            this._socket.close();
        } catch (IOException e) {
            // Already failing
        }
    }

    public InputStream input() throws IOException {return this._socket.getInputStream();}

    public OutputStream output() throws IOException {return this._socket.getOutputStream();}

    public SSLSocket socket() {return this._socket;}

    @Override
    public void close() throws IOException {this._socket.close();}
}
