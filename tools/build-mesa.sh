#!/bin/sh
set -e
cd "$(dirname "$0")/.."
. tools/env.sh
W=$(pwd)
C=5a6bb76986d2d111599baf18e1dcd20b5ffd02c4
API=34
if [ -z "$ANDROID_NDK" ]; then
  for d in /opt/homebrew/share/android-ndk /usr/local/share/android-ndk /opt/local/share/android-ndk; do
    [ -d "$d/toolchains" ] && ANDROID_NDK=$d && break
  done
fi
if [ -z "$ANDROID_NDK" ] && [ "$(uname -s)" = Darwin ]; then
  if [ ! -d ndk/toolchains ]; then
    mkdir -p out
    [ -f out/ndk.dmg ] || curl -fL -o out/ndk.dmg https://dl.google.com/android/repository/android-ndk-r30-darwin.dmg
    echo "285f6c877b0bdd3986b4549a0157f9ffcb653cecdf107837c19c8af1ceff37da  out/ndk.dmg" | shasum -a 256 -c -
    V=$(hdiutil attach -nobrowse -readonly out/ndk.dmg | awk -F'\t' '/\/Volumes\//{print $NF}' | tail -1)
    rm -rf ndk
    cp -R "$V"/AndroidNDK*.app/Contents/NDK ndk
    hdiutil detach "$V" >/dev/null
    rm -f out/ndk.dmg
  fi
  ANDROID_NDK=$(pwd)/ndk
fi
if [ -z "$ANDROID_NDK" ] && [ "$(uname -s)" = Linux ]; then
  if [ ! -d ndk/toolchains ]; then
    # Google makes the NDK for Linux only for x86_64
    [ "$(uname -m)" = x86_64 ] || { echo "The Android NDK for Linux runs only on x86_64 computers"; exit 1; }
    mkdir -p out
    [ -f out/ndk.zip ] || curl -fL -o out/ndk.zip https://dl.google.com/android/repository/android-ndk-r30-linux.zip
    echo "753611f410d002cfcd3f3dc2ef49aad532089d3180b436c060a90bf0fcb64df2  out/ndk.zip" | sha256sum -c - || { rm -f out/ndk.zip; exit 1; }
    rm -rf ndk out/ndk.tmp
    mkdir out/ndk.tmp
    unzip -q out/ndk.zip -d out/ndk.tmp
    mv out/ndk.tmp/android-ndk-r30 ndk
    rm -rf out/ndk.tmp out/ndk.zip
  fi
  ANDROID_NDK=$(pwd)/ndk
fi
[ -d "$ANDROID_NDK/toolchains" ] || { echo "Android NDK not found. Get r30 from https://developer.android.com/ndk/downloads and set ANDROID_NDK to its folder"; exit 1; }
TC=$(ls -d "$ANDROID_NDK"/toolchains/llvm/prebuilt/*/bin | head -1)
[ "$PM" = brew ] && PATH=$(brew --prefix)/opt/bison/bin:$PATH
[ "$PM" = port ] && PATH=/opt/local/bin:$PATH
mkdir -p mesa out/mesa
if [ ! -d mesa/src/.git ]; then
  git init -q mesa/src
  git -C mesa/src remote add origin https://github.com/LineageOS/android_external_mesa
fi
if [ "$(cat mesa/stamp 2>/dev/null)" != "$C $(cat gpu/mesa/*.patch gpu/mesa-ip8.patch | cksum)" ]; then
  git -C mesa/src fetch -q --depth 1 origin $C
  git -C mesa/src checkout -q -f FETCH_HEAD
  git -C mesa/src clean -fdq
  git -C mesa/src apply "$W"/gpu/mesa/*.patch
  git -C mesa/src apply "$W"/gpu/mesa-ip8.patch
  rm -rf mesa/build
  echo "$C $(cat gpu/mesa/*.patch gpu/mesa-ip8.patch | cksum)" > mesa/stamp
fi
if [ ! -x mesa/venv/bin/python3 ]; then
  python3 -m venv mesa/venv
  mesa/venv/bin/pip install -q Mako==1.3.10 MarkupSafe==3.0.2 packaging==24.2 PyYAML==6.0.2
fi
PATH=$W/mesa/venv/bin:$PATH
cat > mesa/cross.txt <<EOF
[binaries]
c = '$TC/aarch64-linux-android$API-clang'
cpp = '$TC/aarch64-linux-android$API-clang++'
ar = '$TC/llvm-ar'
strip = '$TC/llvm-strip'
[built-in options]
c_link_args = ['-static-libstdc++']
cpp_link_args = ['-static-libstdc++']
[host_machine]
system = 'android'
cpu_family = 'aarch64'
cpu = 'armv8'
endian = 'little'
EOF
if [ ! -f mesa/build/build.ninja ]; then
  meson setup mesa/build mesa/src --cross-file mesa/cross.txt \
    -Dplatforms=android -Dandroid-stub=true -Dplatform-sdk-version=$API \
    -Dgallium-drivers=xdroid -Dvulkan-drivers= -Dtools= \
    -Degl=enabled -Dgles1=enabled -Dgles2=enabled -Dopengl=true -Dglx=disabled -Dgbm=disabled \
    -Degl-lib-suffix=_mesa -Dgles-lib-suffix=_mesa \
    -Dllvm=disabled -Dvalgrind=disabled -Dlibunwind=disabled -Dlmsensors=disabled \
    -Dandroid-libbacktrace=disabled -Dxmlconfig=disabled -Dzstd=disabled -Dexpat=disabled \
    -Dcpp_rtti=false -Dbuildtype=release -Db_ndebug=true \
    -Dallow-fallback-for=libdrm -Dforce_fallback_for=libdrm -Dlibdrm:default_library=static
fi
ninja -C mesa/build
cp mesa/build/src/egl/libEGL_mesa.so mesa/build/src/mesa/glapi/es1api/libGLESv1_CM_mesa.so mesa/build/src/mesa/glapi/es2api/libGLESv2_mesa.so mesa/build/src/gallium/targets/dri/libgallium_dri.so out/mesa/
ls -l out/mesa
