#!/usr/bin/env bash
# Run the README's Linux install commands in a disposable container (CI only).
#
#   test_linux_install.sh flatpak <file-or-URL> [screenshot.png]
#   test_linux_install.sh deb     <file-or-URL> [screenshot.png]
#
# Must run as root inside a throwaway container (docker run --privileged ...).
# Installs packages, then exercises the installed app with synthetic images only.
set -euo pipefail

if [ ! -f /.dockerenv ] || [ "${CI:-}" != "true" ]; then
    echo "Refusing to run outside a disposable CI container." >&2
    exit 2
fi

KIND=$1
SOURCE=$2
SHOT=${3:-}
HERE=$(cd "$(dirname "$0")" && pwd)
APP=io.github.morbok.RecoverySuite
. /etc/os-release
FAMILY="$ID ${ID_LIKE:-}"
echo "== $PRETTY_NAME ($KIND)"

if [ "${STAGE:-root}" = root ]; then
# Distribution prerequisites (root). The flatpak/apt lines are the ones the README shows.
case "$FAMILY" in
    *ubuntu*|*debian*)
        export DEBIAN_FRONTEND=noninteractive
        apt-get update -q
        apt-get install -y -q curl python3 xvfb xauth x11-apps x11-utils imagemagick dbus
        if [ "$KIND" = flatpak ]; then apt-get install -y -q flatpak; fi
        ;;
    *fedora*)
        dnf install -y -q curl python3 xorg-x11-server-Xvfb xorg-x11-xauth xwd xwininfo ImageMagick dbus-daemon which
        if [ "$KIND" = flatpak ]; then dnf install -y -q flatpak; fi
        ;;
    *arch*)
        pacman -Syu --noconfirm --needed curl python xorg-server-xvfb xorg-xauth xorg-xwd xorg-xwininfo imagemagick dbus which
        if [ "$KIND" = flatpak ]; then pacman -S --noconfirm --needed flatpak; fi
        ;;
    *)
        echo "Unsupported distribution: $FAMILY" >&2
        exit 2
        ;;
esac

if [ "$KIND" = deb ]; then
    # --- README commands (the user's sudo part) -------------------------------
    mkdir -p /tmp/deb
    case "$SOURCE" in http*://*) (cd /tmp/deb && curl -fLO "$SOURCE") ;; *) cp "$SOURCE" /tmp/deb/ ;; esac
    cd /tmp/deb
    apt-get install -y ./*.deb
    # --------------------------------------------------------------------------
fi
# Desktops always run the system D-Bus. Ubuntu 24.04's Flatpak needs it to install a
# bundle; newer Flatpak (Fedora/Arch) would instead query desktop-only services on it.
if [ "$KIND" = flatpak ] && [[ "$FAMILY" == *ubuntu* || "$FAMILY" == *debian* ]] \
    && command -v dbus-daemon >/dev/null && [ ! -S /run/dbus/system_bus_socket ]; then
    mkdir -p /run/dbus
    dbus-uuidgen --ensure 2>/dev/null || true
    dbus-daemon --system --fork
fi
# Everything else runs as an ordinary desktop user, as on a real machine.
id tester >/dev/null 2>&1 || useradd -m tester
runuser -u tester -- env -i PATH="$PATH" HOME=/home/tester USER=tester CI=true STAGE=user \
    bash "$0" "$KIND" "$SOURCE"
if [ -n "$SHOT" ] && [ -f /home/tester/rs-install-test/screen.png ]; then
    cp /home/tester/rs-install-test/screen.png "$SHOT"
    echo "Screenshot: $SHOT"
fi
echo "== PASS: $PRETTY_NAME $KIND install, synthetic recovery and X11 window"
exit 0
fi

# ---------------------------------------------------------------- user stage
WORK=$HOME/rs-install-test
rm -rf "$WORK" && mkdir -p "$WORK" && cd "$WORK"

if [ "$KIND" = flatpak ]; then
    # --- README commands -----------------------------------------------------
    flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
    case "$SOURCE" in http*://*) curl -fLO "$SOURCE" ;; /*) cp "$SOURCE" . ;; *) cp "$OLDPWD/$SOURCE" . ;; esac
    flatpak install --user -y ./RecoverySuite-x86_64.flatpak
    # --------------------------------------------------------------------------
    flatpak info --user "$APP"
    CLI=(flatpak run --user --command=RecoverySuite_CLI "$APP")
    GUI=(flatpak run --user "$APP")
else
    CLI=(/usr/bin/RecoverySuite_CLI)
    GUI=(/usr/bin/RecoverySuite_GUI)
fi

# Synthetic recovery: FAT/NTFS images built in memory, never a real disk.
python3 - "$HERE" "$WORK" "${CLI[@]}" <<'PY'
import hashlib, subprocess, sys
from pathlib import Path
sys.path.insert(0, sys.argv[1])
from fuzz_corpus import fixtures
work, cli = Path(sys.argv[2]), sys.argv[3:]
for name, content in fixtures().items():
    if name == 'signature.img':
        continue
    source = work / name
    source.write_bytes(content)
    out = work / (name + '-out'); out.mkdir()
    method = 'files' if name.startswith('fat') else 'ntfs-files'
    r = subprocess.run([*cli, 'image', method, str(source), '--output', str(out)], capture_output=True, timeout=120)
    assert r.returncode == 0, r.stderr.decode(errors='replace')
    assert (out / 'HELLO.TXT').read_bytes() == b'hello', name
    assert hashlib.sha256(source.read_bytes()).digest() == hashlib.sha256(content).digest()
print('Installed CLI recovered synthetic FAT/NTFS files exactly')
PY

# Real X11 display (Xvfb): the window must stay open and draw.
export XDG_RUNTIME_DIR=/tmp/xdg-runtime-$USER && mkdir -p -m 0700 "$XDG_RUNTIME_DIR"
Xvfb :99 -screen 0 1280x800x24 >/dev/null 2>&1 &
XVFB=$!
export DISPLAY=:99
sleep 2
RUN=(); command -v dbus-run-session >/dev/null && RUN=(dbus-run-session --)
"${RUN[@]}" "${GUI[@]}" >"$WORK/gui.log" 2>&1 &
APP_PID=$!
sleep 12
if ! kill -0 "$APP_PID" 2>/dev/null; then
    echo "GUI exited during startup:" >&2
    cat "$WORK/gui.log" >&2
    exit 1
fi
# A live process is not enough: the main window itself must be on screen. Match its
# class (the title is not printable in the C locale) and skip Qt's 1x1 helper window.
if ! xwininfo -root -tree | grep -qE '"RecoverySuite"\) +[0-9]{3,}x[0-9]{3,}'; then
    echo "No RecoverySuite window appeared:" >&2
    xwininfo -root -tree >&2
    cat "$WORK/gui.log" >&2
    exit 1
fi
if command -v magick >/dev/null; then IM=magick; else IM=convert; fi
xwd -root -silent | "$IM" xwd:- "$WORK/screen.png"
kill "$APP_PID" 2>/dev/null || true
kill "$XVFB" 2>/dev/null || true
echo "User stage passed"
