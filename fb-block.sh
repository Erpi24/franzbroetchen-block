#!/bin/bash
set -euo pipefail

label=local.fb-block
domain="gui/$(id -u)"
service="$domain/$label"
app="$HOME/Applications/FB-Block.app"
agent="$HOME/Library/LaunchAgents/$label.plist"
source_dir=$(cd -- "$(dirname -- "$0")" && pwd -P)

case ${1:-install} in
    install)
        mkdir -p "$HOME/Applications" "$HOME/Library/LaunchAgents"
        stage=$(mktemp -d "$HOME/Applications/.fb-block.XXXXXX")
        trap 'rm -rf -- "$stage"' EXIT
        bundle="$stage/FB-Block.app"
        contents="$bundle/Contents"
        mkdir -p "$contents/MacOS"
        clang -std=c17 -Os -Wall -Wextra -Werror \
            "$source_dir/fb-block.c" -framework ApplicationServices \
            -o "$contents/MacOS/fb-block"
        info="$contents/Info.plist"
        plutil -create xml1 "$info"
        plutil -insert CFBundleIdentifier -string "$label" "$info"
        plutil -insert CFBundleExecutable -string fb-block "$info"
        plutil -insert CFBundleName -string FB-Block "$info"
        plutil -insert CFBundlePackageType -string APPL "$info"
        plutil -insert CFBundleVersion -string 1 "$info"
        plutil -insert LSUIElement -bool YES "$info"
        codesign --sign - "$bundle"
        codesign --verify --strict "$bundle"

        plist="$stage/$label.plist"
        plutil -create xml1 "$plist"
        plutil -insert Label -string "$label" "$plist"
        plutil -insert ProgramArguments -array "$plist"
        plutil -insert ProgramArguments.0 -string "$app/Contents/MacOS/fb-block" "$plist"
        plutil -insert AssociatedBundleIdentifiers -array "$plist"
        plutil -insert AssociatedBundleIdentifiers.0 -string "$label" "$plist"
        plutil -insert LimitLoadToSessionType -string Aqua "$plist"
        plutil -insert KeepAlive -bool YES "$plist"
        plutil -lint "$info" "$plist"

        if launchctl print "$service" >/dev/null 2>&1; then
            launchctl bootout "$service"
        fi
        if [[ -e "$app" ]]; then
            mv -- "$app" "$stage/previous.app"
        fi
        mv -- "$bundle" "$app"
        mv -- "$plist" "$agent"
        launchctl enable "$service"
        launchctl bootstrap "$domain" "$agent"
        ;;
    status)
        launchctl print "$service"
        ;;
    restart)
        launchctl kickstart -k "$service"
        ;;
    uninstall)
        if launchctl print "$service" >/dev/null 2>&1; then
            launchctl bootout "$service"
        fi
        rm -f -- "$agent"
        rm -rf -- "$app"
        ;;
    *)
        printf 'Verwendung: %s [install|status|restart|uninstall]\n' "$0" >&2
        exit 2
        ;;
esac
