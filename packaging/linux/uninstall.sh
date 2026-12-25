#!/usr/bin/env bash
# Removes what install.sh made. The library, the settings and the saved sign-ins stay.
set -euo pipefail
fail() { echo "uninstall.sh: $*" >&2; exit 1; }
install_dir=${GAMENODE_INSTALL_DIR:-$HOME/.local/opt/gamenode-desktop-blood}
marker=$install_dir/.gamenode-desktop-install
[[ ! -L $install_dir && -f $marker ]] || fail "GameNode Desktop is not installed in $install_dir"
grep -Fxq 'product=app.gamenode.desktop.blood' "$marker" || fail "$install_dir belongs to another program"
entry=$(sed -n 's/^entry=//p' "$marker")

# Each menu entry goes only when it names this copy. The second one is what a sign-in leaves.
if [[ -f $entry ]] && grep -Fxq "X-GameNode-Directory=$install_dir" "$entry"; then rm -f -- "$entry"; fi
# A sign-in leaves gamenode-blood-<id>.desktop, and older versions gamenode-blood.desktop, where XDG_DATA_HOME
# says, in ~/.local/share/applications, or beside the menu entry.
data_home=${XDG_DATA_HOME:-}
[[ $data_home == /* ]] || data_home=$HOME/.local/share
for dir in "$data_home/applications" "$HOME/.local/share/applications" "$(dirname -- "$entry")"; do
    for sign_in in "$dir"/gamenode-blood.desktop "$dir"/gamenode-blood-*.desktop; do
        if [[ -f $sign_in && ! -L $sign_in ]] && grep -Fxq "Exec=\"$install_dir/gamenode\" %u" "$sign_in"; then rm -f -- "$sign_in"; fi
    done
done
if command -v update-desktop-database >/dev/null; then update-desktop-database "$(dirname -- "$entry")" 2>/dev/null || true; fi

for name in gamenode gamenode-login lib plugins assets gamenode.png LICENSE.txt install.sh uninstall.sh .next .old .gamenode-desktop-install; do
    rm -rf -- "${install_dir:?}/$name"
done
rmdir -- "$install_dir" 2>/dev/null || echo "Other files stay in $install_dir"
echo 'Removed GameNode Desktop. Your library and settings were kept.'
