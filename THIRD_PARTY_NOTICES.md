# Third party notices

libx is under the MIT license (see `LICENSE`). It also holds or uses the following code.

| Component | Version | License | Use |
| --------- | ------- | ------- | --- |
| [JSON for Modern C++](https://github.com/nlohmann/json) | 3.x | MIT | public headers of libx |
| [toml++](https://github.com/marzer/tomlplusplus) | 3.x | MIT | built inside `x::app` |
| [QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) | 1.x | MIT | built inside `x::security` (`src/x/security/pairing/qrcodegen/`) |
| [Botan](https://botan.randombit.net) (SPAKE2+ and what it needs) | 3.14.1 | BSD-2-Clause | built inside `x::security` (`src/x/security/pairing/botan/`) and `android/xid` |
| [BIP-39 English word list](https://github.com/trezor/python-mnemonic) | - | MIT, Copyright (c) 2013-2016 Pavol Rusnak | built inside `x::security` (`src/x/security/tls/words.cpp`, full notice there) |
| [jsQR](https://github.com/cozmo/jsQR) | 1.x | Apache 2.0 | QR code reader of the Android shell (`android/shell/vendor/`) |

The Windows (`mingw64-`) packages hold a copy of the JSON for Modern C++ headers (`include/x/thirdparty/`).

## JSON for Modern C++

Copyright (c) 2013-2025 Niels Lohmann

## toml++

Copyright (c) Mark Gillard

## QR Code generator

Copyright (c) Project Nayuki

## Botan

```text
Copyright (C) 1999-2026 The Botan Authors
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions, and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions, and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```

## MIT License (JSON for Modern C++, toml++, QR Code generator)

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## jsQR

Apache License 2.0: the whole text is beside the file, in `android/shell/vendor/LICENSE-jsQR.txt`
(`share/libx/android/shell/vendor/` once installed).
