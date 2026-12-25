# xid Java library

What an application of the xsuite needs to use the identity of a phone: the client of `xid.apk`, the pairing
when `xid.apk` is absent, the sessions with a computer and the native code. Package `io.github.tsukini22.x.xid`,
nothing here depends on the `xid` application.

## Add it
With the [Android shell](../shell/README.md), one line in `app.conf`:

```bash
XID=1
```

Without the shell, take from this folder (`android/xid` of a checkout, `/usr/share/libx/android/xid` installed):

| What | Where |
| ---- | ----- |
| Java | the sources of `src/` |
| Native | `bash native/build_native.sh xidpake.aar` (needs the NDK), for both ways of pairing |
| Android | `minSdk` 29, or guard every call with `Xid.supported()` |

```xml
<uses-permission android:name="android.permission.INTERNET" />
<queries>
    <package android:name="io.github.tsukini22.xid" />
</queries>
```

`build_native.sh [<libx>] <output.aar>` takes the PAKE of the libx it belongs to (`<libx>`: another checkout or install
prefix) and needs the headers of libutils (`UTILS_INCLUDE`, default `/usr/include/utils`). The apk then holds Botan
(Simplified BSD): name it in the notices of the application.

## Outside the apk
- `android/assets/apps.txt` of `xid`: package, name and signing digest of the application, else it is refused.
- On the computer: the server declares its rights (`x::xid::Rights`) and serves the session of libx.

## Calls
```java
Xid xid = new Xid(context, "xtty"); // the name of its server on the computers

xid.refresh(state -> show(state)); // at each start and after each session

// State.CONSENT: ask the user through xid
startActivityForResult(xid.consent(), CONSENT);
// in onActivityResult
Xid.State state = xid.consented(data);

// State.ALONE only: xid is absent, the application pairs for itself (worker thread)
Codes.Target target = Codes.qr(scanned); // or Codes.address("host:port", "", digits)
Computers.Computer computer = xid.pair(target, Collections.emptyList());

// State.HELD or ALONE (worker thread)
for (Computers.Computer known : xid.computers()) list(known.name, known.rights);
try (Session session = xid.connect(computer.id, host, port, 10_000)) {
    if (session.ask("shell")) talk(session.input(), session.output()); // "shell": the right xtty:shell
}
```

| State | Meaning |
| ----- | ------- |
| `HELD` | `xid` gives the identity |
| `CONSENT` | the user has not allowed this application yet |
| `ALONE` | no `xid`: the application holds its own key |
| `REFUSED` | `xid` refused, or its answer could not be used |

`host` and `port` of `connect` are those of the server of the application, not those of the pairing. `pair`,
`connect` and `ask` throw `XidFailure`: `why` says what happened, `getMessage()` says it in English or French.
An application may throw one too (`new XidFailure(XidFailure.Why.NO_RIGHT)`).

A server which speaks JSON after `ask` (`Connection::send` / `receive` in C++) is answered with `session.send(json)`
and `session.receive(timeout)`: one message of 256 KiB at most. A failure of one of them, a silence longer than the
timeout included, closes the session. One thread may send while another one receives.

## Installed after a pairing
When `xid.apk` comes after an application which paired alone, `refresh` moves to the key of `xid` and reports
the old one: `xid` then shows the command which replaces it on the computer.
