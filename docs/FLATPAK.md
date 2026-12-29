# Install RecoverySuite on Linux

The x86_64 Flatpak packages RecoverySuite against the KDE/Qt runtime, so you do not
need Ubuntu or Ubuntu's Qt libraries. CachyOS/Arch, Fedora and other Linux desktops
can install it when Flatpak and a compatible x86_64 system are available.

## Install

Install Flatpak if needed: Ubuntu/Debian `sudo apt install flatpak`; CachyOS/Arch
`sudo pacman -S --needed flatpak`; Fedora already includes it. Then:

```sh
flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
curl -fLO https://github.com/morbok/RecoverySuite/releases/download/linux-latest/RecoverySuite-x86_64.flatpak
curl -fLO https://github.com/morbok/RecoverySuite/releases/download/linux-latest/RecoverySuite-x86_64.flatpak.sha256
sha256sum -c RecoverySuite-x86_64.flatpak.sha256
flatpak install --user -y ./RecoverySuite-x86_64.flatpak
flatpak run io.github.morbok.RecoverySuite
```

The first install also downloads the matching KDE runtime from Flathub (large, once).
After installing Flatpak for the first time, log out and back in so the application
menu shows Flatpak apps; `flatpak run` works immediately.

If it does not start, run `flatpak run io.github.morbok.RecoverySuite` in a terminal
and include the printed error when reporting the problem.

The application is not currently listed on Flathub. Each successful `main` build
replaces the `linux-latest` download. To update, run the same commands again with
`--reinstall` added to `flatpak install`. The shared KDE runtime updates with `flatpak update`.

## Source disks and permissions

The bundle requests device access and host-file access for source selection,
disk images and recovery destinations. It has no network permission. It may
communicate only with the host UDisks2 service on the system bus; it does not
request an unrestricted system bus or host-command execution.

Device permission does not make the application root. Choose **Authorize read-only
access…** if a source cannot be opened. The host must have UDisks2, polkit and a
working desktop authentication agent. Source volumes must be unmounted first.
The application does not unmount, repair or write to the source.

Destination folders must be on another physical disk. Use a normal host folder
such as `/run/media/<user>/<destination>/Recovered`. Do not grant extra global
permissions or run Flatpak as root to bypass a rejected source.

## Verification and removal

The install block above checks the download against its `.sha256` file. The release
also carries `manifest.json`, which names the source commit and CI run.

Remove the application with `flatpak uninstall --user io.github.morbok.RecoverySuite`.

Builds and installed-package checks run on disposable GitHub runners. No
application execution or disk tests are performed on the user's workstation.
Physical hardware, desktop authentication and failing-drive behavior still need
separate qualification; passing sandbox tests does not establish those results.

## Maintainer build (CI / evaluation machines)

```sh
git archive --format=tar --output=packaging/flatpak/recoverysuite-source.tar HEAD
flatpak-builder --user --install-deps-from=flathub --repo=flatpak-repo flatpak-build packaging/flatpak/io.github.morbok.RecoverySuite.json
flatpak build-bundle flatpak-repo RecoverySuite-x86_64.flatpak io.github.morbok.RecoverySuite prototype --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo
```

Only tracked source enters the build archive. Local assistant configuration,
credentials, disk images and other ignored files are never bundled.
