#!/bin/bash
# Build the Stack-chan remote APK without Gradle: aapt2 + javac + d8 + apksigner from the Android SDK.
# Output: android/build/stackchan-remote.apk.  Frames come from gym/scenes.h (same drawing as the robot).
# usage: android/build.sh [--no-frames]
set -euo pipefail
cd "$(dirname "$0")"
SDK=${ANDROID_HOME:-/opt/homebrew/share/android-commandlinetools}
BT=$SDK/build-tools/35.0.0
JAR=$SDK/platforms/android-35/android.jar
export JAVA_HOME=${JAVA_HOME:-/opt/homebrew/opt/openjdk@21}
export PATH="$JAVA_HOME/bin:$PATH"
KS=$HOME/.android/stackchan-remote.keystore      # stays outside the repo; same key keeps updates installable
B=build

if [ "${1:-}" != "--no-frames" ]; then
  clang++ -std=c++17 -O2 -Wall -o ../gym/host/preview_host ../gym/host/preview_host.cpp
  rm -rf $B/frames && mkdir -p $B/frames
  ../.venv/bin/python -I make_frames.py $B/frames 100
fi

rm -rf $B/assets $B/res $B/classes $B/dex $B/*.apk $B/res.zip
mkdir -p $B/assets $B/res/mipmap-xxxhdpi $B/classes $B/dex
cp -R assets/ui $B/assets/ui
cp -R $B/frames $B/assets/frames
cp icon.png $B/res/mipmap-xxxhdpi/ic_launcher.png

$BT/aapt2 compile --dir $B/res -o $B/res.zip
$BT/aapt2 link -o $B/base.apk -I "$JAR" --manifest AndroidManifest.xml -R $B/res.zip -A $B/assets \
  --min-sdk-version 33 --target-sdk-version 34 --version-code 1 --version-name 1.0 -0 webp
javac -source 17 -target 17 -Xlint:-options -cp "$JAR" -d $B/classes $(find src -name '*.java')
$BT/d8 --min-api 33 --lib "$JAR" --output $B/dex $(find $B/classes -name '*.class')
(cd $B/dex && zip -q ../base.apk classes.dex)
$BT/zipalign -f -p 4 $B/base.apk $B/aligned.apk

if [ ! -f "$KS" ]; then
  mkdir -p "$(dirname "$KS")"
  keytool -genkeypair -keystore "$KS" -storepass stackchan -keypass stackchan -alias remote \
    -keyalg RSA -keysize 2048 -validity 10000 -dname "CN=Stack-chan remote" >/dev/null 2>&1
fi
$BT/apksigner sign --ks "$KS" --ks-pass pass:stackchan --key-pass pass:stackchan --ks-key-alias remote \
  --out $B/stackchan-remote.apk $B/aligned.apk
$BT/apksigner verify $B/stackchan-remote.apk
ls -lh $B/stackchan-remote.apk
