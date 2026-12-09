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
# Sale: build/finishline-android.apk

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

echo "== 1/5 libfinishline.so =="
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
    -o build/android/libfinishline.so $OBJS \
    "$ANDROID_RAYLIB_A" \
    -landroid -lEGL -lGLESv2 -lOpenSLES -llog -lm -latomic

echo "== 2/5 assets para el APK (anidados bajo assets/ para respetar las rutas del codigo) =="
rm -rf build/apk_assets build/apk_zip
mkdir -p build/apk_assets
cp -r assets build/apk_assets/assets

echo "== 3/5 APK base con aapt2 =="
"$ANDROID_BT/aapt2" link -o build/finishline-unsigned.apk \
    -I "$ANDROID_JAR" \
    --manifest android/AndroidManifest.xml \
    --min-sdk-version $API --target-sdk-version 34 \
    --version-code 1 --version-name 1.0 \
    -A build/apk_assets

echo "== 4/5 libreria nativa dentro del APK =="
mkdir -p build/apk_zip
cp build/finishline-unsigned.apk build/apk_zip/finishline.zip
mkdir -p build/apk_zip/lib/arm64-v8a
cp build/android/libfinishline.so build/apk_zip/lib/arm64-v8a/
(cd build/apk_zip && zip -qr ../finishline-unsigned.apk lib)

echo "== 5/5 alineado y firma (keystore debug) =="
KEYSTORE="${FINISHLINE_KEYSTORE:-build/finishline-debug.keystore}"
if [ ! -f "$KEYSTORE" ]; then
    keytool -genkeypair -keystore "$KEYSTORE" -alias finishline -keyalg RSA \
        -keysize 2048 -validity 10000 -storepass finishline123 \
        -keypass finishline123 \
        -dname "CN=1th-finishline Debug, O=1th, C=ES" >/dev/null
fi
"$ANDROID_BT/zipalign" -f 4 build/finishline-unsigned.apk build/finishline-aligned.apk
"$ANDROID_BT/apksigner" sign --ks "$KEYSTORE" --ks-pass pass:finishline123 \
    --key-pass pass:finishline123 \
    --out build/finishline-android.apk build/finishline-aligned.apk
"$ANDROID_BT/apksigner" verify build/finishline-android.apk \
    && echo "APK verificado: build/finishline-android.apk"
