#!/usr/bin/env bash
# Installs GameNode Desktop (Blood) for the current user. The released GameNode Desktop has another
# folder, menu entry and data, so both can stay installed. The sign-in address (app.gamenode) is not
# registered here: the program takes it during a sign-in and gives it back afterwards.
set -euo pipefail
fail() { echo "install.sh: $*" >&2; exit 1; }
[[ $# == 0 ]] || fail 'this program takes no arguments (GAMENODE_INSTALL_DIR sets the folder)'
source_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd -P)
install_dir=${GAMENODE_INSTALL_DIR:-$HOME/.local/opt/gamenode-desktop-blood}
marker=$install_dir/.gamenode-desktop-install
entry=${XDG_DATA_HOME:-$HOME/.local/share}/applications/gamenode.desktop
names=(gamenode gamenode-login lib plugins assets gamenode.png LICENSE.txt install.sh uninstall.sh)

# Look at everything before the first change, so a bad package leaves the installed copy as it is.
[[ $install_dir == /* && ! -L $install_dir ]] || fail 'use an absolute folder that is not a link'
[[ $install_dir != *[$'\n\r\t"`$%\\']* ]] || fail 'use a folder without quotes, $, %, \, tabs and line breaks'
[[ $source_dir != "$install_dir" ]] || fail 'start it from the extracted package, not from the installed folder'
for name in "${names[@]}"; do [[ -e $source_dir/$name ]] || fail "the package does not contain $name"; done
if [[ -d $install_dir ]]; then
    if [[ -f $marker ]]; then
        grep -Fxq 'product=app.gamenode.desktop.blood' "$marker" || fail "$install_dir belongs to another program"
    elif [[ -n $(ls -A -- "$install_dir") ]]; then fail "$install_dir is not empty and was not made by this installer"; fi
elif [[ -e $install_dir ]]; then fail "$install_dir is not a folder"; fi
if [[ -L $entry ]] || { [[ -e $entry ]] && ! grep -Fxq 'X-GameNode-Owner=app.gamenode.desktop.blood' "$entry"; }; then
    fail "$entry belongs to another program"
fi

mkdir -p -- "$install_dir" "$(dirname -- "$entry")"
# The mark comes first: an installation that stops halfway can be repeated or removed.
printf 'product=app.gamenode.desktop.blood\nentry=%s\n' "$entry" > "$marker"
# All files are copied before the first one changes, so a full disk leaves the installed copy as it is.
# A program that runs keeps the old files: they are moved away, not overwritten.
next=$install_dir/.next
old=$install_dir/.old
undo() {
    for name in "${names[@]}"; do
        if [[ -e $old/$name ]]; then rm -rf -- "${install_dir:?}/$name"; mv -- "$old/$name" "$install_dir/"; fi
    done
    rm -rf -- "$next" "$old"
}
trap undo EXIT
rm -rf -- "$next" "$old"
mkdir -- "$next" "$old"
for name in "${names[@]}"; do cp -R -- "$source_dir/$name" "$next/"; done
chmod 755 "$next"/{gamenode,gamenode-login,install.sh,uninstall.sh} "$next"/plugins/*/gamenode-plugin-*
for name in "${names[@]}"; do
    if [[ -e $install_dir/$name ]]; then mv -- "$install_dir/$name" "$old/"; fi
    mv -- "$next/$name" "$install_dir/"
done
trap - EXIT
rm -rf -- "$next" "$old"
cat > "$entry" <<EOF
[Desktop Entry]
Type=Application
Name=GameNode Desktop (Blood)
Comment=Your game library
Exec="$install_dir/gamenode"
Icon=$install_dir/gamenode.png
Terminal=false
Categories=Game;
StartupWMClass=gamenode
X-GameNode-Owner=app.gamenode.desktop.blood
X-GameNode-Directory=$install_dir
EOF
if command -v update-desktop-database >/dev/null; then update-desktop-database "$(dirname -- "$entry")" 2>/dev/null || true; fi
echo "Installed: $install_dir/gamenode"
