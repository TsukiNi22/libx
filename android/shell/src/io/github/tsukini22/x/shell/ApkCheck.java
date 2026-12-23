// A downloaded application must be this one, signed by the same key (the installer checks it again)
package io.github.tsukini22.x.shell;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.content.pm.SigningInfo;
import android.os.Build;
import java.io.File;
import java.util.HashSet;
import java.util.Set;

final class ApkCheck {
    private ApkCheck() {}

    static void verify(Context context, File apk) throws Exception {
        PackageManager manager = context.getPackageManager();
        int flags = Build.VERSION.SDK_INT >= 28 ? PackageManager.GET_SIGNING_CERTIFICATES : PackageManager.GET_SIGNATURES;
        PackageInfo installed = manager.getPackageInfo(context.getPackageName(), flags);
        PackageInfo downloaded = manager.getPackageArchiveInfo(apk.getPath(), flags);

        // Some versions of Android 9 give no signing information for a file
        if (downloaded != null && signers(downloaded, true).isEmpty()) downloaded = manager.getPackageArchiveInfo(apk.getPath(), PackageManager.GET_SIGNATURES);
        if (downloaded == null) throw new Exception("the downloaded file is not an application");
        if (!context.getPackageName().equals(downloaded.packageName)) throw new Exception("the downloaded application is another one: " + downloaded.packageName);
        Set<String> current = signers(installed, false);
        if (current.isEmpty() || !signers(downloaded, true).containsAll(current)) throw new Exception("the downloaded application is not signed by the key of this one");
    }

    // sha256 of the signing certificates; history: the former ones of a rotated key too
    @SuppressWarnings("deprecation")
    private static Set<String> signers(PackageInfo info, boolean history) {
        Set<String> out = new HashSet<>();
        Signature[] signatures = info.signatures;

        if (Build.VERSION.SDK_INT >= 28 && info.signingInfo != null) {
            SigningInfo signing = info.signingInfo;
            signatures = signing.getApkContentsSigners();
            if (history && !signing.hasMultipleSigners()) add(out, signing.getSigningCertificateHistory());
        }
        add(out, signatures);
        return out;
    }

    private static void add(Set<String> out, Signature[] signatures) {
        if (signatures == null) return;
        for (Signature signature: signatures) out.add(Pins.sha256(signature.toByteArray()));
    }
}
