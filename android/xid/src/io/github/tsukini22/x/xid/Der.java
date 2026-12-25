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
##  @file Der.java

File Description:
##  Just enough DER to write a certificate
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.io.ByteArrayOutputStream;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;

public final class Der {
    private Der() {}

    static byte[] join(byte[]... parts) {
        ByteArrayOutputStream out = new ByteArrayOutputStream();

        for (byte[] part : parts) out.write(part, 0, part.length);
        return out.toByteArray();
    }

    static byte[] tag(int tag, byte[]... parts) {
        byte[] body = join(parts);
        ByteArrayOutputStream out = new ByteArrayOutputStream();

        out.write(tag);
        if (body.length < 128) {
            out.write(body.length);
        } else {
            byte[] length = BigInteger.valueOf(body.length).toByteArray();
            int skip = length[0] == 0 ? 1 : 0;

            out.write(0x80 | (length.length - skip));
            out.write(length, skip, length.length - skip);
        }
        out.write(body, 0, body.length);
        return out.toByteArray();
    }

    static byte[] sequence(byte[]... parts) {return tag(0x30, parts);}

    static byte[] integer(BigInteger value) {return tag(0x02, value.toByteArray());}

    static byte[] octets(byte[] value) {return tag(0x04, value);}

    static byte[] bits(int unused, byte[] value) {return tag(0x03, new byte[] {(byte) unused}, value);}

    static byte[] truth() {return tag(0x01, new byte[] {(byte) 0xff});}

    static byte[] utf8(String value) {return tag(0x0c, value.getBytes(StandardCharsets.UTF_8));}

    static byte[] oid(String dotted) {
        String[] parts = dotted.split("\\.");
        ByteArrayOutputStream out = new ByteArrayOutputStream();

        out.write(Integer.parseInt(parts[0]) * 40 + Integer.parseInt(parts[1]));
        for (int i = 2; i < parts.length; ++i) {
            long value = Long.parseLong(parts[i]);
            int shift = 0;

            while (value >>> (shift + 7) != 0) shift += 7;
            for (; shift > 0; shift -= 7) out.write((int) (0x80 | ((value >>> shift) & 0x7f)));
            out.write((int) (value & 0x7f));
        }
        return tag(0x06, out.toByteArray());
    }
}
