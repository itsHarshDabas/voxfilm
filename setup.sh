#!/bin/bash
# Installs what the engine needs on Ubuntu 24.04 (x86-64): compiler, Embree 4, ffmpeg, and Intel Open Image Denoise into third/oidn.
set -euo pipefail
cd "$(dirname "$0")"
SUDO=; [ "$(id -u)" = 0 ] || SUDO=sudo
$SUDO apt-get update -q
$SUDO apt-get install -y -q g++ libembree-dev curl
command -v ffmpeg >/dev/null || $SUDO apt-get install -y -q ffmpeg
V=2.3.3; N=oidn-$V.x86_64.linux
SHA=3c385230d9e6f63527ba72f2229594dbac5051674219d72e0044b5d0b841796f
if [ ! -e third/oidn/lib/libOpenImageDenoise.so ]; then
  mkdir -p third; T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
  curl -fL --retry 3 -o "$T/o.tgz" "https://github.com/RenderKit/oidn/releases/download/v$V/$N.tar.gz"
  echo "$SHA  $T/o.tgz" | sha256sum -c -
  tar xzf "$T/o.tgz" -C "$T"; rm -rf third/oidn; mv "$T/$N" third/oidn
fi
echo "ready: run ./build.sh"
