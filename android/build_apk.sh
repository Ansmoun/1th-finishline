#!/bin/sh
# build_apk.sh - compila el juego para Android (arm64) y genera el APK.
#
# Metodo (replicado de Musi, Ansmoun/Musi tools/build_apk.sh): NDK + raylib
# PLATFORM_ANDROID + empaquetado manual con aapt2/zipalign/apksigner, sin
# gradle ni codigo Java (NativeActivity con hasCode=false).
#
# Requiere:
#   ANDROID_NDK   ruta al NDK (ej: /tmp/android/android-ndk-r27c)
#   ANDROID_BT    build-tools (ej: /tmp/android/bt/android-14)
#   ANDROID_JAR   android.jar (ej: /tmp/android/plat/android-34/android.jar)
#   JAVA_HOME     JDK 17 (para keytool/apksigner)
#   RAYLIB_SRC    fuente de raylib ya compilada para Android:
#                   make -C "$RAYLIB_SRC" PLATFORM=PLATFORM_ANDROID \
#                        ANDROID_NDK=... ANDROID_ARCH=arm64 ANDROID_API_VERSION=24
#
# Uso:  sh android/build_apk.sh
# Sale: build/shakotan-android.apk

set -e

ANDROID_NDK="${ANDROID_NDK:?falta ANDROID_NDK}"
ANDROID_BT="${ANDROID_BT:?falta ANDROID_BT}"
ANDROID_JAR="${ANDROID_JAR:?falta ANDROID_JAR}"
RAYLIB_SRC="${RAYLIB_SRC:?falta RAYLIB_SRC (raylib compilado para Android)}"
ANDROID_RAYLIB_A="${ANDROID_RAYLIB_A:-$RAYLIB_SRC/libraylib.a}"

API=24
ARCH=arm64
CC="$ANDROID_NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android$API-clang"
RAYLIB_SRC="$(cd "$RAYLIB_SRC" && pwd)"

cd "$(dirname "$0")/.."
mkdir -p build/android

echo "== 1/5 libshakotan.so =="
OBJS=""
for f in src/*.c; do
    o="build/android/$(basename "${f%.c}").o"
    $CC -O2 -std=c99 -fPIC -D_DEFAULT_SOURCE -DPLATFORM_ANDROID \
        -Wall -Wno-unused-function \
        -I"$RAYLIB_SRC" -Iinclude -Itools/chars -I"$ANDROID_NDK/sources/android/native_app_glue" \
        -c "$f" -o "$o"
    OBJS="$OBJS $o"
done

$CC -shared -Wl,--wrap=fopen -Wl,-u,ANativeActivity_onCreate \
    -o build/android/libshakotan.so $OBJS \
    "$ANDROID_RAYLIB_A" \
    -landroid -lEGL -lGLESv2 -lOpenSLES -llog -lm -latomic

echo "== 2/5 assets para el APK (anidados bajo assets/ para respetar las rutas del codigo) =="
rm -rf build/apk_assets build/apk_zip
mkdir -p build/apk_assets
cp -r assets build/apk_assets/assets

echo "== 3/5 APK base con aapt2 =="
if [ -d android/res ]; then
    "$ANDROID_BT/aapt2" compile --dir android/res -o build/apk_res.zip
fi
RES_ARGS=""
[ -f build/apk_res.zip ] && RES_ARGS="build/apk_res.zip"
"$ANDROID_BT/aapt2" link -o build/shakotan-unsigned.apk \
    -I "$ANDROID_JAR" \
    --manifest android/AndroidManifest.xml \
    --min-sdk-version $API --target-sdk-version 34 \
    --version-code 1 --version-name 1.0 \
    $RES_ARGS \
    -A build/apk_assets

echo "== 4/5 libreria nativa dentro del APK =="
mkdir -p build/apk_zip
cp build/shakotan-unsigned.apk build/apk_zip/shakotan.zip
mkdir -p build/apk_zip/lib/arm64-v8a
cp build/android/libshakotan.so build/apk_zip/lib/arm64-v8a/
(cd build/apk_zip && zip -qr ../shakotan-unsigned.apk lib)

echo "== 5/5 alineado y firma (keystore debug) =="
KEYSTORE="${SHAKOTAN_KEYSTORE:-build/shakotan-debug.keystore}"
if [ ! -f "$KEYSTORE" ]; then
    keytool -genkeypair -keystore "$KEYSTORE" -alias shakotan -keyalg RSA \
        -keysize 2048 -validity 10000 -storepass shakotan123 \
        -keypass shakotan123 \
        -dname "CN=ShakoTan Debug, O=ShakoTan, C=ES" >/dev/null
fi
"$ANDROID_BT/zipalign" -f 4 build/shakotan-unsigned.apk build/shakotan-aligned.apk
"$ANDROID_BT/apksigner" sign --ks "$KEYSTORE" --ks-pass pass:shakotan123 \
    --key-pass pass:shakotan123 \
    --out build/shakotan-android.apk build/shakotan-aligned.apk
"$ANDROID_BT/apksigner" verify build/shakotan-android.apk \
    && echo "APK verificado: build/shakotan-android.apk"
