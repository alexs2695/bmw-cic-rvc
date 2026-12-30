#!/bin/zsh -f
# Local macOS rebuild using the SDK and Linux guest of bmw-cic-emulator.
set -eu
umask 077
cd -- "${0:A:h}/.."
cache="$HOME/Library/Caches/bmw-cic-emulator/build"
sdk="$cache/repo/third_party/downloads/qnx632-sdk"
libs="$HOME/Library/Application Support/BMW CIC Emulator/E91-K10185A/inputs/proc/boot"
[[ -d "$sdk" && -d "$libs" ]] || { print -u2 'QNX-SDK oder lokale E91-Bibliotheken fehlen.'; exit 1; }
work=$(mktemp -d "$cache/park-build.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
cp -R src specs stubs "$work/"
mkdir -p "$work/lab"
cp lab/video.c lab/gf.h lab/guides.h "$work/lab/"
limactl shell bmw-cic -- docker run --rm --platform linux/386 --network none \
    -v "$sdk:/sdk:ro" -v "$work:/work" -w /work --entrypoint /bin/sh \
    bmw-cic-sh4-sdk:qnx632 -euc '
        setup-sdk.sh
        GCC="$QNX_HOST/usr/bin/ntosh-gcc-3.3.5 -m4 -ml -fno-delayed-branch -fpic"
        n=0
        while read -r name; do
            n=$((n + 1))
            echo "void stub$n(void) __asm__(\"$name\"); void stub$n(void) {}"
        done < stubs/libAppFramework.A.so.syms > stub.c
        $GCC -shared -nostdlib -Wl,-soname,libAppFramework.A.so -o libAppFramework.A.so stub.c
        $GCC -DE91_QEMU_1019C -O2 -Wall -Wl,-Bsymbolic -fno-exceptions -fno-builtin \
            -specs=specs/ecpp-ne.specs -shared -o ParkingMenu.so src/*.cpp libAppFramework.A.so \
            -L$QNX_TARGET/shle/lib/gcc/3.3.5 -lecpp-ne -lcxa -lecpp-ne -lm
        X=sh-unknown-nto-qnx6.3.0
        # The local SDK lacks GF. Only the regular import table goes in the ELF.
        sed -n "s/^extern [a-z]* \\(gf_[a-z_]*\\)(.*/\\1/p" lab/gf.h | while read -r name; do
            echo "void $name(void) {}"
        done > gf_stub.c
        $GCC -shared -nostdlib -Wl,-soname,libgf.so.1 -o libgf.so.1 gf_stub.c
        $X-gcc -m4 -O2 -std=gnu99 -Wall -o e91-video lab/video.c ./libgf.so.1
    '
python3 -I tools/check_imports.py "$work/ParkingMenu.so" "$libs/libAppFramework.A.so" \
    "$libs/libCoreFramework.A.so" "$libs/libecpp-ne.so.4" "$libs/libc.so.2" "$libs/libm.so.2"
python3 -I tools/check_imports.py "$work/e91-video" "$libs/libc.so.2" "$libs/libgf.so.1"
mkdir -p lab/out/PRK
cp "$work/e91-video" lab/out/
cp package/PRK/ParkingMenu.{manifest,xml} "$work/ParkingMenu.so" lab/out/PRK/
