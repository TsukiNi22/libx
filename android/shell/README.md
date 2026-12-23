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
| `MIN_SDK` | `24` | oldest Android |
| `KEYSTORE`, `KEY_ALIAS` | `release.jks`, `SCHEME` | signing key, generated when missing, never committed |

The password of the keystore is `X_KEYSTORE_PASS` (default `<KEY_ALIAS>-local`).

## Security

- A host is trusted by the sha256 of its certificate: shown and confirmed, or given by the link (`fp`).
- A link opened by another application never pins a certificate without a confirmation.
- The camera and the microphone are only given to the pinned host (and to the scanner page of the application).
- A downloaded update must have the same application id and be signed by the same key (and match the sha256 of the
  website), before the installer of the system asks the user.

## Third party

`vendor/jsQR.js`: [jsQR](https://github.com/cozmo/jsQR), Apache 2.0 (`vendor/LICENSE-jsQR.txt`).
