// Versions x.y.z.n compared number by number, suffixes like -pre ignored (plain Java)
package io.github.tsukini22.x.shell;

public final class Versions {
    private Versions() {}

    // 1 when a > b, -1 when a < b, 0 when they are the same
    public static int compare(String a, String b) {
        String[] x = a.split("[-+]")[0].split("\\.");
        String[] y = b.split("[-+]")[0].split("\\.");

        for (int i = 0; i < Math.max(x.length, y.length); ++i) {
            long p = i < x.length ? number(x[i]) : 0;
            long q = i < y.length ? number(y[i]) : 0;
            if (p != q) return p < q ? -1 : 1;
        }
        return 0;
    }

    private static long number(String part) {
        try {
            return Long.parseLong(part.replaceAll("[^0-9]", ""));
        } catch (NumberFormatException e) {
            return 0;
        }
    }
}
