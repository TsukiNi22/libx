# libx: known limits

## Platforms
- `security`, `net`, `mcp`, `term`, `suite`: Linux and Windows.
- macOS: not tested; `app` has folders, commands and autostart but no user service or timer; `desktop` lists the
  windows only, without workspaces or key capture.
- Windows: the user service and timer of `app` do not exist; `suite` always reports the service as `none`; `desktop`
  has no workspaces.

## `x::security`, `x::net`, `x::mcp`
- The pairing code needs OpenSSL 3.2 (Argon2id): older ones throw `Encryption`. Post-quantum key exchange needs 3.5.
- A local socket checks the account of its peer on Linux and macOS only; on Windows the ACL of its folder guards it.
- A request answered later (`routeAsync`) keeps its connection: the next ones of this connection wait.
- MCP over HTTP runs the tool on the loop of the HTTP server: quick tools only.
- `Exposure::stop` blocks up to 10 s while the UPnP mapping is removed.
- `connect_websocket` blocks its caller during the TCP connection.
- A websocket callback must capture a `weak_ptr` of its socket, not a `shared_ptr`.

## `x::xid`
- The browser cookie is one for a host, whatever the port; with `Secure` it is not sent over plain HTTP.
- A QR code needs OpenSSL 3.2, as the pairing code does.
- A list received from another computer is believed 7 days: a change made there is seen at the next connection to it.
- The Java library of `android/xid` has no test in libx; pairing needs its native part, built with the NDK.

## `x::term`
- `read_secret` reads one line; the typed characters are not hidden when the input is not a terminal.
- A `Session` lives as long as the process that owns it.
- Cells keep 2 combining marks at most; the old X10 mouse report is ignored.
- A terminal is restored on SIGINT, SIGTERM and SIGHUP (`Loop::keepSignals()` to handle them yourself), not on SIGKILL
  or a crash.

## `x::ui`, `x::web`
- Screen readers do not read the content of the terminal widget.
- `Assets::answer` ignores `Accept-Encoding`: the files of a pack are always sent with gzip.
- Text pairs of the design have a contrast of 4.5 at least; `line` on `bg` (light) is a decorative
  border (2.9).
- `testkit_web` needs Firefox; the load errors of a script are collected only for pages using `x.js`.

## `x::suite`
- A release feed is valid one year: an application not released for a year has no update until its next one.
- A feed older than the last one accepted is refused (its sequence), when the application gives a state file.
- `fetch_signed` proves who wrote a document, not that it is the last one: an older one can be served again.
- The headers of a fetch go to every address it reads (curl keeps `Authorization` and `Cookie` to the first host).
- No list of refused versions: it is a setting of the application.

## `x::desktop`
- The keys can not be captured on Wayland without access to the input devices, nor on macOS. The capture sees every
  key, passwords included.
- GNOME on Wayland needs a Shell extension; the one of xmouse can not move or close and only accepts `xmouse`.
- wlroots compositors other than Sway and Hyprland: no access to the windows.
- KWin goes through temporary scripts, the window ids are hashes.
- The `wl-clipboard` watch reads every second; `TextWatch::start` must not be called from its own callback.
- uinput, XTest, KWin, GNOME, `wl-clipboard`, the layouts and the Windows / macOS backends have no automatic test.

## `android/shell`
- A link opened by another application never pins a certificate without a confirmation.
- No camera capture in the file chooser of the pages.
- `AARS`: nothing is resolved, permissions of a library are not added.

## `ci`
- Without the GPG secrets the RPM of a release are not signed (a warning, not a failure). DEB and Arch packages are
  signed in the repositories only.
- `SHA256SUMS` proves that `install.ps1` downloaded the published file, not who published it: no Authenticode signature.
