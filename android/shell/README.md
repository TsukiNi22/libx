# Android shell

The Android application of a program of the suite: the web pages of a host in a WebView, its certificate pinned, its
address typed or read from a QR code, the application updated from the host (or a website). No Gradle.

```bash
android/shell/build_apk.sh path/to/app.conf [output folder]
android/shell/check.sh    # tests of the plain Java (links, versions)
```

## app.conf

Bash assignments; a path is relative to the folder of the file.

```bash
ID=dev.tsukini.xdesk              # application id: the same one updates an installed application
NAME=xdesk                        # label
SCHEME=xdesk                      # xdesk://host:port?fp=AB:CD..&code=K7F29QXM4
ICON=res/drawable/icon.xml        # .png or vector .xml
PORT=47800
VERSION_FROM=../CMakeLists.txt    # or VERSION=x.y.z
```

| Key | Default | Meaning |
| --- | ------- | ------- |
| `ID`, `NAME`, `SCHEME`, `ICON` | required | identity |
| `VERSION` / `VERSION_FROM` | required | `VERSION_FROM` adds the commit count: `x.y.z.n` |
| `VERSION_CODE` | from the version | Android version code |
| `PORT` | `443` | of an address without port |
| `START_PATH` | `/` | page of a host (ex: `/pad`) |
| `PREFERENCES` | `SCHEME` | preferences file (keys `host`, `fp`, `last`, `recent`) |
| `APK` | `SCHEME` | a host serves `/app/version` and `/app/<APK>.apk` |
| `UPDATE` | `1` | self update |
| `UPDATE_SITE` | none | `https://.../app/` with `version.json` and `<APK>.apk` |
| `QR` | `1` | scanner of the connect screen |
| `CAMERA` | `QR` | camera of the pages of the host |
| `MICROPHONE` | `0` | microphone of the pages of the host |
| `KEEP_AWAKE` | `1` | the screen stays on |
| `ACCENT` | `#3ddc97` | color |
| `EYEBROW`, `TITLE`, `LEAD` (+ `_FR`) | generic | texts of the connect screen |
| `HOOK` | none | class implementing `io.github.tsukini22.x.shell.Hook` |
| `SOURCES`, `ASSETS`, `RES` | none | folders of Java, assets, resources of the application |
| `PERMISSIONS` | none | more permissions (`VIBRATE`, or a full name) |
| `MANIFEST_APPLICATION` | none | XML added inside `<application>` (services...) |
| `ACTIVITY` | the connect screen | launcher activity of the application (full Java class name, in `SOURCES`) |
| `AARS` | none | `.aar` libraries, separated by spaces (ex: `libs/arcore.aar`) |
| `MIN_SDK` | `24`, `29` with `XID=1` | oldest Android |
| `XID` | `0` | `1`: the identity of xid, see below |
| `KEYSTORE`, `KEY_ALIAS` | `release.jks`, `SCHEME` | signing key, generated when missing, never committed |

The password of the keystore is `X_KEYSTORE_PASS` (default `<KEY_ALIAS>-local`).

## Identity of xid (`XID`)

`XID=1` adds the [xid Java library](../xid/README.md) to the application: its sources, its native part (needs the
NDK in `ANDROID_NDK_HOME` and the headers of libutils) and the `<queries>` of `xid.apk`; `INTERNET` is already there.
Without it the apk does not change. The application must not keep its own copy of the library in `SOURCES`. With a
`MIN_SDK` under 29, guard every call with `Xid.supported()`.

## Libraries (`AARS`)

Each `.aar` gives its classes (and `libs/*.jar`), its native libraries (`jni/<abi>/` to `lib/<abi>/`), its assets, its
resources (with its `R` class) and, from its manifest, the `<queries>` and what is inside `<application>`. What the
application declares wins. Its permissions are not added: name them in `PERMISSIONS` (the build says which). Nothing is
resolved: the libraries an `.aar` depends on are listed in `AARS` too.

## For the code of an application

| Java | Offers |
| ---- | ------ |
| `Shell.openPinned(context, origin, path)` | `HttpsURLConnection` to the pinned host, trusting its certificate only, without redirects; throws when no host is pinned or `origin` is another one |
| `Ui` | `colors(context)` (light or dark), `tr`, `french`, `dp`, `text`, `button`, `row` |
| `Hook` | native code beside the pages (`HOOK`) |

A hook may also:

| Method | Gives |
| ------ | ----- |
| `entry()`, `chosen(activity)` | a button of the connect screen and its tap |
| `result(activity, request, result, data)` | `onActivityResult` for what it started (request `8` is taken) |
| `((ShellActivity) activity).pinned(origin)` | the certificate fingerprint pinned for `origin`, `""` when none |
| `((ShellActivity) activity).scan(prefix, found)` | a QR code starting with `prefix` (`xid:1?`), `""` when cancelled |

`scan` needs `QR=1` or `CAMERA=1`.

With `ACTIVITY`, the screens of the shell are not started: set `QR=0` when the application has no camera, and `UPDATE=0`
when it does not install packages.

## Pairing code of a link

The code of `<scheme>://host:port?fp=..&code=..` is never put in a URL (histories, logs). Once the page of the host is
loaded, the shell gives it `window.xPairingCode` and the event `x-pairing-code` (`detail`: the code); the page sends it
in the body of a request or on its socket.

```js
const paired = code => fetch("/api/pair", {method: "POST", body: JSON.stringify({code})});
if (window.xPairingCode) paired(window.xPairingCode);
else window.addEventListener("x-pairing-code", event => paired(event.detail), {once: true});
```

## Security

- A host is trusted by the sha256 of its certificate: shown and confirmed, or given by the link (`fp`).
- A link opened by another application never pins a certificate without a confirmation.
- The camera and the microphone are only given to the pinned host (and to the scanner page of the application).
- A downloaded update must have the same application id and be signed by the same key (and match the sha256 of the
  website), before the installer of the system asks the user.

## Third party

`vendor/jsQR.js`: [jsQR](https://github.com/cozmo/jsQR), Apache 2.0 (`vendor/LICENSE-jsQR.txt`).
