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
mkdir -p "$work/vehicle" "$work/PRK"
cp vehicle/observe.inc "$work/vehicle/"
cp package/PRK/ParkingMenu.{manifest,xml} "$work/PRK/"
if [[ ${1:-} == --reuse-plugin ]]; then
    # Match the exact three files already installed by the existing release.
    cp vehicle/out/PRK/ParkingMenu.{so,xml,manifest} "$work/PRK/"
elif [[ $# == 0 ]]; then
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
            $GCC -DE91_CAR_1019C -O2 -Wall -Wl,-Bsymbolic -fno-exceptions -fno-builtin \
                -specs=specs/ecpp-ne.specs -shared -o PRK/ParkingMenu.so src/*.cpp libAppFramework.A.so \
                -L$QNX_TARGET/shle/lib/gcc/3.3.5 -lecpp-ne -lcxa -lecpp-ne -lm
        '
else
    print -u2 'Usage: vehicle/build.sh [--reuse-plugin]'
    exit 1
fi
python3 -I tools/check_imports.py "$work/PRK/ParkingMenu.so" "$libs/libAppFramework.A.so" \
    "$libs/libCoreFramework.A.so" "$libs/libecpp-ne.so.4" "$libs/libc.so.2" "$libs/libm.so.2"
mkdir -p "$work/lab"
cp lab/gf.h "$work/lab/"
cp vehicle/installer.c vehicle/transaction.inc vehicle/menu.{c,h} vehicle/screen.c "$work/vehicle/"
python3 -I vehicle/make_payload.py "$work" "$libs/../../usr/Hmi/bin/HmiMain"
limactl shell bmw-cic -- docker run --rm --platform linux/386 --network none \
    -v "$sdk:/sdk:ro" -v "$work:/work" -w /work --entrypoint /bin/sh \
    bmw-cic-sh4-sdk:qnx632 -euc '
        setup-sdk.sh
        GCC=sh-unknown-nto-qnx6.3.0-gcc
        for lib in gf lmgr; do
            sed -n "s/^extern [a-z]* \\(${lib}[a-zA-Z_]*\\)(.*/\\1/p" vehicle/screen.c lab/gf.h |
                sort -u | while read -r name; do
                    echo "void $name(void) {}"
                done > stub.c
            if [ "$lib" = gf ]; then soname=libgf.so.1; else soname=libproject_qnxapp_collect_srvlayermanager_client.so; fi
            $GCC -m4 -ml -shared -nostdlib -Wl,-soname,"$soname" -o "$lib.so" stub.c
        done
        for language in DE EN; do
            suffix=
            flags=
            if [ "$language" = EN ]; then
                suffix=-EN
                flags=-DE91_MENU_EN
            fi
            for name in MAINT REHEARSE; do
                TEST=
                if [ "$name" = "REHEARSE" ]; then TEST="-DE91_REHEARSAL -DE91_HMI_FIXTURE"; fi
                $GCC -m4 -ml -O2 -Wall -W -std=gnu99 -DE91_MENU $flags $TEST -o "$name$suffix" \
                    vehicle/installer.c vehicle/menu.c vehicle/screen.c ./gf.so ./lmgr.so \
                    "$QNX_TARGET/shle/usr/lib/libz.a"
            done
        done
    '
for name in MAINT MAINT-EN; do
    python3 -I tools/check_imports.py "$work/$name" "$libs/libc.so.2" "$libs/libgf.so.1" \
        "$libs/libproject_qnxapp_collect_srvlayermanager_client.so"
done
mkdir -p vehicle/out/PRK
cp "$work"/PRK/ParkingMenu.* vehicle/out/PRK/
cp "$work"/{MAINT,MAINT-EN,REHEARSE,REHEARSE-EN,vehicle/payload.h} vehicle/out/
