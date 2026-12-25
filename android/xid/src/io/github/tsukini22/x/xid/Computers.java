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
##  @file Computers.java

File Description:
##  The computers this phone knows, what they give it and the lists they signed
\**************************************************************/

package io.github.tsukini22.x.xid;

import android.content.Context;
import java.io.File;
import java.io.IOException;
import java.security.GeneralSecurityException;
import java.util.ArrayList;
import java.util.List;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

public final class Computers {
    public static final class Computer {
        public final String id;
        public final String name;
        public final String host;
        public final int port; // of the pairing
        public final String certificate; // PEM of the device
        public final List<String> rights; // what this phone may do there, as of the last list heard
        public final long paired; // ms
        public final List<String> dropped = new ArrayList<>(); // applications this phone no longer gives it to
        public final String self; // the id this phone has there
        public boolean held; // the pairing is the one of xid, not of this application
        public boolean refused; // its list says that the key of this phone is revoked
        long version; // of the list
        JSONObject list; // the signed document, to carry to the other computers

        Computer(String id, String name, String host, int port, String certificate, List<String> rights, long paired, String self) {
            this.id = id;
            this.name = name;
            this.host = host;
            this.port = port;
            this.certificate = certificate;
            this.rights = rights;
            this.paired = paired;
            this.self = self;
        }

        private JSONObject json() throws JSONException {
            JSONObject value = new JSONObject().put("id", this.id).put("name", this.name).put("host", this.host).put("port", this.port)
                .put("certificate", this.certificate).put("rights", new JSONArray(this.rights)).put("paired", this.paired)
                .put("self", this.self).put("dropped", new JSONArray(this.dropped)).put("held", this.held)
                .put("refused", this.refused).put("version", this.version);

            return this.list == null ? value : value.put("list", this.list);
        }

        private static List<String> strings(JSONArray array) throws JSONException {
            List<String> strings = new ArrayList<>();

            for (int i = 0; array != null && i < array.length(); ++i) strings.add(array.getString(i));
            return strings;
        }

        private static Computer from(JSONObject value) throws JSONException {
            Computer computer = new Computer(value.getString("id"), value.getString("name"), value.getString("host"),
                value.optInt("port"), value.getString("certificate"), strings(value.getJSONArray("rights")),
                value.optLong("paired"), value.optString("self"));

            computer.dropped.addAll(strings(value.optJSONArray("dropped")));
            computer.held = value.optBoolean("held");
            computer.refused = value.optBoolean("refused");
            computer.version = value.optLong("version");
            computer.list = value.optJSONObject("list");
            return computer;
        }

        // The applications it gives this phone a right in
        public List<String> apps() {
            List<String> apps = new ArrayList<>();

            for (String right : this.rights) {
                String app = right.substring(0, Math.max(0, right.indexOf(':')));

                if (!app.isEmpty() && !app.equals("xid") && !apps.contains(app)) apps.add(app);
            }
            return apps;
        }

        public boolean gives(String app) {return this.apps().contains(app);}

        private void without(String app) {this.rights.removeIf(right -> right.startsWith(app + ":"));}

        // Stays removed even when the computer gives it again
        private void drop(String app) {
            if (!this.dropped.contains(app)) this.dropped.add(app);
            this.without(app);
        }
    }

    // A computer this application paired with and xid now knows: its old key is to be revoked there
    public static final class Replaced {
        public final String old;
        public final String computer;

        Replaced(String old, String computer) {
            this.old = old;
            this.computer = computer;
        }
    }

    private Computers() {}

    private static File file(Context context) {return new File(context.getFilesDir(), "xid-computers.json");}

    private static File refused(Context context) {return new File(context.getFilesDir(), "xid-revoked.json");}

    private static JSONArray array(File file) throws IOException, JSONException {
        String content = Files.read(file);

        return content.isEmpty() ? new JSONArray() : new JSONArray(content);
    }

    public static synchronized List<Computer> load(Context context) throws IOException, JSONException {
        JSONArray array = array(file(context));
        List<Computer> computers = new ArrayList<>();

        for (int i = 0; i < array.length(); ++i) computers.add(Computer.from(array.getJSONObject(i)));
        return computers;
    }

    private static void save(Context context, List<Computer> computers) throws IOException, JSONException {
        JSONArray array = new JSONArray();

        for (Computer computer : computers) array.put(computer.json());
        Files.write(file(context), array.toString());
    }

    public static synchronized Computer find(Context context, String id) throws IOException, JSONException {
        for (Computer computer : load(context))
            if (computer.id.equals(id)) return computer;
        return null;
    }

    public static synchronized List<String> revokedIds(Context context) throws IOException, JSONException {
        return Computer.strings(array(refused(context)));
    }

    // false: this computer was revoked on this phone, for ever
    public static synchronized boolean add(Context context, Computer computer) throws IOException, JSONException {
        if (revokedIds(context).contains(computer.id)) return false;

        List<Computer> computers = load(context);

        for (Computer known : computers)
            if (known.id.equals(computer.id)) known.dropped.forEach(computer::drop);
        computers.removeIf(known -> known.id.equals(computer.id));
        computers.add(computer);
        save(context, computers);
        return true;
    }

    // A list a session or an application brought: believed only when the computer it names signed it, and never older
    public static synchronized boolean heard(Context context, JSONObject document)
        throws GeneralSecurityException, IOException, JSONException {
        String issuer = SignedList.issuer(document);
        List<Computer> computers = load(context);

        for (Computer computer : computers) {
            if (!computer.id.equals(issuer)) continue;

            JSONObject content = SignedList.open(document, Chains.read(computer.certificate));

            if (content == null || content.getLong("version") < computer.version) return false;

            JSONObject entry = content.getJSONObject("devices").optJSONObject(computer.self);

            computer.version = content.getLong("version");
            computer.list = document;
            computer.refused = content.getJSONObject("revoked").has(computer.self);
            computer.rights.clear();
            if (entry != null && !computer.refused) computer.rights.addAll(Computer.strings(entry.getJSONArray("scopes")));
            computer.dropped.forEach(computer::without);
            save(context, computers);
            return true;
        }
        return false;
    }

    // Whether the list of that computer says that `device` is revoked there
    public static synchronized boolean revokedThere(Context context, String computer, String device)
        throws GeneralSecurityException, IOException, JSONException {
        Computer known = find(context, computer);

        if (known == null || known.list == null) return false;

        JSONObject content = SignedList.open(known.list, Chains.read(known.certificate));

        return content != null && content.getJSONObject("revoked").has(device);
    }

    // Issuer and version of each list held
    static synchronized JSONObject versions(Context context) throws IOException, JSONException {
        JSONObject versions = new JSONObject();

        for (Computer computer : load(context))
            if (computer.list != null) versions.put(computer.id, computer.version);
        return versions;
    }

    // The lists `theirs` does not have yet: a computer which was off learns the news from this phone
    static synchronized List<JSONObject> newer(Context context, JSONObject theirs) throws IOException, JSONException {
        List<JSONObject> lists = new ArrayList<>();

        for (Computer computer : load(context))
            if (computer.list != null && (!theirs.has(computer.id) || theirs.getLong(computer.id) < computer.version)) lists.add(computer.list);
        return lists;
    }

    // The computer says it gives nothing in this application: until it says otherwise
    static synchronized void lose(Context context, String id, String app) throws IOException, JSONException {
        List<Computer> computers = load(context);

        for (Computer computer : computers)
            if (computer.id.equals(id)) computer.without(app);
        save(context, computers);
    }

    // The rights of one application only
    public static synchronized void drop(Context context, String id, String app) throws IOException, JSONException {
        List<Computer> computers = load(context);

        for (Computer computer : computers)
            if (computer.id.equals(id)) computer.drop(app);
        save(context, computers);
    }

    // Every application of the phone refuses it, for ever
    public static synchronized void revoke(Context context, String id) throws IOException, JSONException {
        List<Computer> computers = load(context);

        if (!revokedIds(context).contains(id)) Files.write(refused(context), array(refused(context)).put(id).toString());
        computers.removeIf(known -> known.id.equals(id));
        save(context, computers);
    }

    // xid: what an application of the phone needs to reach the computers, only those which give it a right
    public static synchronized JSONArray of(Context context, String app) throws IOException, JSONException {
        JSONArray array = new JSONArray();

        for (Computer computer : load(context)) {
            if (!computer.gives(app)) continue;
            computer.rights.removeIf(right -> !right.startsWith(app + ":"));
            array.put(computer.json());
        }
        return array;
    }

    // What xid gives replaces what it gave before; its pairing takes the place of the one of the application
    static synchronized List<Replaced> holder(Context context, JSONArray given, String self) throws IOException, JSONException {
        List<Computer> computers = load(context);
        List<Replaced> replaced = new ArrayList<>();
        List<String> revoked = revokedIds(context);

        computers.removeIf(known -> known.held);
        for (int i = 0; i < given.length(); ++i) {
            JSONObject value = given.getJSONObject(i);
            Computer computer = Computer.from(value.put("self", self).put("held", true));

            if (revoked.contains(computer.id)) continue;
            for (Computer known : computers)
                if (known.id.equals(computer.id) && !known.self.equals(self)) replaced.add(new Replaced(known.self, known.id));
            computers.removeIf(known -> known.id.equals(computer.id));
            computers.add(computer);
        }
        save(context, computers);
        return replaced;
    }

    static synchronized void forgetHeld(Context context) throws IOException, JSONException {
        List<Computer> computers = load(context);

        if (computers.removeIf(known -> known.held)) save(context, computers);
    }
}
