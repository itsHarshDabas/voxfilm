#!/bin/bash
# Optional, after setup.sh: lets the engine render on an NVIDIA RTX card. Works on Ubuntu and in MSYS2 UCRT64 / Git Bash on Windows.
# Downloads into third/ only (about 100-200 MB): OptiX headers, the NVRTC compiler, and on Windows the Open Image Denoise build that
# can use the card. No CUDA toolkit or Visual Studio needed, just the normal NVIDIA driver. NVIDIA's parts have their own licences.
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p third; T=$(mktemp -d -p third); trap 'rm -rf "$T"' EXIT
get(){ curl -fL --retry 3 -o "$1" "$2"; [ -z "${3:-}" ] || echo "$3  $1" | sha256sum -c -; }
unpack(){ if command -v unzip >/dev/null; then unzip -q "$1" -d "$2"; elif command -v python3 >/dev/null; then python3 -m zipfile -e "$1" "$2"; else mkdir -p "$2"; /c/Windows/System32/tar.exe -xf "$1" -C "$2"; fi; }
if [ ! -e third/optix/include/optix.h ]; then # 9.0 works with every driver that supports RTX 50 cards (570 or newer)
  get "$T/optix.tgz" https://github.com/NVIDIA/optix-dev/archive/refs/tags/v9.0.0.tar.gz
  tar xzf "$T/optix.tgz" -C "$T"; rm -rf third/optix; mv "$T"/optix-dev-9.0.0 third/optix
fi
P=https://files.pythonhosted.org/packages
case "$(uname -s)" in
  MINGW*|MSYS*)
    if [ ! -e third/nvrtc/nvrtc64_120_0.dll ]; then
      get "$T/n.zip" $P/52/de/823919be3b9d0ccbf1f784035423c5f18f4267fb0123558d58b813c6ec86/nvidia_cuda_nvrtc_cu12-12.9.86-py3-none-win_amd64.whl 72972ebdcf504d69462d3bcd67e7b81edd25d0fb85a2c46d3ea3517666636349
      unpack "$T/n.zip" "$T/n"; mkdir -p third/nvrtc; find "$T/n" -name 'nvrtc*.dll' ! -name '*.alt.dll' -exec cp {} third/nvrtc/ \;
    fi
    if [ ! -e third/oidn/bin/OpenImageDenoise_device_cuda.dll ]; then
      V=2.3.3; N=oidn-$V.x64.windows
      get "$T/o.zip" https://github.com/RenderKit/oidn/releases/download/v$V/$N.zip
      unpack "$T/o.zip" "$T/o"; rm -rf third/oidn; mv "$T/o/$N" third/oidn; rm -f third/oidn/bin/*.exe
    fi;;
  *)
    if [ ! -e third/nvrtc/libnvrtc.so.12 ]; then
      get "$T/n.zip" $P/b8/85/e4af82cc9202023862090bfca4ea827d533329e925c758f0cde964cb54b7/nvidia_cuda_nvrtc_cu12-12.9.86-py3-none-manylinux2010_x86_64.manylinux_2_12_x86_64.whl 210cf05005a447e29214e9ce50851e83fc5f4358df8b453155d5e1918094dcb4
      unpack "$T/n.zip" "$T/n"; mkdir -p third/nvrtc; find "$T/n" -name 'libnvrtc*.so*' ! -name '*.alt.*' -exec cp {} third/nvrtc/ \;
    fi;;
esac
echo "ready: run ./build.sh again. It now renders on the GPU when it finds one (gpu=0 for the CPU)."
