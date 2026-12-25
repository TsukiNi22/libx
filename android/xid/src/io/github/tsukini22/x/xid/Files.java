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
##  @file Files.java

File Description:
##  The small files of the private folder
\**************************************************************/

package io.github.tsukini22.x.xid;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;

public final class Files {
    private Files() {}

    public static String read(InputStream stream) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] block = new byte[4096];

        for (int size = stream.read(block); size > 0; size = stream.read(block)) out.write(block, 0, size);
        return new String(out.toByteArray(), StandardCharsets.UTF_8);
    }

    // "": no such file
    public static String read(File file) throws IOException {
        if (!file.exists()) return "";
        try (InputStream stream = new FileInputStream(file)) {
            return read(stream);
        }
    }

    // Written beside then renamed: never half a file
    public static void write(File file, String content) throws IOException {
        File next = new File(file.getPath() + ".new");

        try (FileOutputStream out = new FileOutputStream(next)) {
            out.write(content.getBytes(StandardCharsets.UTF_8));
            out.getFD().sync();
        }
        if (!next.renameTo(file)) throw new IOException("Cannot write " + file.getName());
    }
}
