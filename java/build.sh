#!/bin/sh
# Compiles the Java classes to dex/classes.dex. Only needed after changing them:
# the result is kept in the project so that building does not require a JDK.
# Needs javac and d8 in the PATH, and ANDROID_HOME.
set -e
cd "$(dirname "$0")"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
jar=$ANDROID_HOME/platforms/android-34/android.jar
# -parameters: without it, d8 8.2 crashes with the classes of newer JDKs
javac -Xlint:-options,-deprecation -parameters -source 8 -target 8 -classpath "$jar" -d "$out" \
        $(find . -name '*.java')
d8 --release --min-api 31 --lib "$jar" --output ../dex $(find "$out" -name '*.class')
ls -l ../dex/classes.dex
