#!/usr/bin/env bash
# Download the pinned native libraries that are not committed: wgpu-native (Linux renderer), the
# WebView2 header and loader (Windows sign-in window) and,
# with --windows-sdk, the Windows SDK/CRT used to cross-build from Linux. Every archive is checked
# against its SHA-256 before it is unpacked.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
wgpu_version=v29.0.1.1
wgpu_sha256=95a4d90c071005a98d03eab348beaa6b07e16eb00d1dcdb9f8348f75eb97ec5a
dest=vendor/ui/linux/third_party/wgpu
if [[ ! -f $dest/lib/libwgpu_native.so ]]; then
    tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
    curl -fsSL --proto '=https' -o "$tmp/wgpu.zip" \
        "https://github.com/gfx-rs/wgpu-native/releases/download/$wgpu_version/wgpu-linux-x86_64-release.zip"
    echo "$wgpu_sha256  $tmp/wgpu.zip" | sha256sum -c - >/dev/null
    mkdir -p "$dest/lib"
    unzip -qo -j "$tmp/wgpu.zip" 'lib/libwgpu_native.so' -d "$dest/lib"
fi
webview2_version=1.0.2903.40
webview2_sha256=ef128016dd1e51c59178c827ed5b8aa3322c57afa8675d930f8109505542ad74
dest=vendor/webview2
if [[ ! -f $dest/x64/WebView2Loader.dll || ! -f packages/login/shim/windows/webview2/WebView2.h ]]; then
    tmp2=$(mktemp -d); trap 'rm -rf "${tmp:-}" "$tmp2"' EXIT
    curl -fsSL --proto '=https' -o "$tmp2/webview2.zip" \
        "https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/$webview2_version"
    echo "$webview2_sha256  $tmp2/webview2.zip" | sha256sum -c - >/dev/null
    mkdir -p "$dest/x64" packages/login/shim/windows/webview2
    unzip -qo -j "$tmp2/webview2.zip" build/native/x64/WebView2Loader.dll -d "$dest/x64"
    unzip -qo -j "$tmp2/webview2.zip" build/native/include/WebView2.h LICENSE.txt -d packages/login/shim/windows/webview2
fi
if [[ ${1:-} == --windows-sdk && ! -d ${GNB_XWIN:-$HOME/.cache/cargo-xwin/xwin}/sdk ]]; then
    command -v xwin >/dev/null || { echo 'Install xwin first: cargo install xwin --locked' >&2; exit 1; }
    xwin --accept-license --arch x86_64 splat --output "${GNB_XWIN:-$HOME/.cache/cargo-xwin/xwin}"
fi
