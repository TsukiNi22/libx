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
##  @file Pake.java

File Description:
##  The native part: the PAKE of libx and Argon2id, which Android does not have
\**************************************************************/

package io.github.tsukini22.x.xid;

public final class Pake implements AutoCloseable {
    private static final boolean AVAILABLE = load();
    private long _handle;

    private static boolean load() {
        try {
            System.loadLibrary("xidpake");
            return true;
        } catch (UnsatisfiedLinkError e) {
            return false; // built without the NDK: no pairing
        }
    }

    public static boolean available() {return AVAILABLE;}

    Pake(String code, byte[] context, String device, String computer) {
        this._handle = create(code, context, device, computer);
    }

    // null: the exchange failed
    byte[] start() {return start(this._handle);}

    byte[] finish(byte[] answer) {return finish(this._handle, answer);}

    byte[] key() {return key(this._handle);}

    @Override
    public void close() {
        if (this._handle != 0) release(this._handle);
        this._handle = 0;
    }

    // Of the secret of a QR code, at the cost of libx (RFC 9106: 64 MiB, 3 passes, 1 lane, 32 bytes); null: failed
    static native byte[] argon2id(byte[] secret, byte[] salt);

    private static native long create(String code, byte[] context, String device, String computer);

    private static native byte[] start(long handle);

    private static native byte[] finish(long handle, byte[] answer);

    private static native byte[] key(long handle);

    private static native void release(long handle);
}
