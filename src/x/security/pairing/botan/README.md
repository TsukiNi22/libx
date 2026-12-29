# Botan, vendored

Minimal amalgamation of [Botan](https://botan.randombit.net) 3.14.1 (BSD-2-Clause, `license.txt`), used by `Pake.cpp` only
for SPAKE2+ (RFC 9383). The files are the unmodified output of `configure.py`: never edit them by hand.

- Archive: `https://botan.randombit.net/releases/Botan-3.14.1.tar.xz`
- SHA-256: `5b85cba0f014d344eb8e9919aee0a3bdc31e16acb05816410025be9bee1e0930`
- Signature: `.asc` of the archive, key `621D AF64 11E1 851C 4CF9 A2E1 6211 EBF1 EFBA DFBC` (Botan Distribution Key)

## Update

`pcurves_secp256r1` is the curve of the ciphersuite: `spake2p` alone builds without any curve.

Check the signature of the new archive, then in an empty folder, once per system (`linux`, `mingw`):

```bash
python3 -I <sources>/configure.py --minimized-build --enable-modules=spake2p,system_rng,hex,pcurves_secp256r1 --amalgamation \
    --disable-asm --cpu=generic --os=<system> --cc=gcc --disable-cc-tests --with-build-dir=build
```

`botan_all.cpp` becomes `botan_all_linux.cpp` / `botan_all_windows.cpp`; `botan_all.h` is the Linux one (the MinGW one only
adds `BOTAN_HAS_DYNAMIC_LOADER`, which nothing reads).

The audit of Botan by BSI (ended March 2025) covered it up to 3.7.1: its SPAKE2+ (3.13.0) was not part of it.
