<div align="center">

<h1>RecoverySuite</h1>

[![Windows](https://img.shields.io/badge/Windows-x64-0078D4?style=for-the-badge)](#windows)
[![Linux](https://img.shields.io/badge/Linux-Ubuntu%20%7C%20Fedora%20%7C%20Arch-4A86CF?style=for-the-badge)](#linux)
[![MIT License](https://img.shields.io/badge/License-MIT-16A085?style=for-the-badge)](LICENSE)
[![Prototype](https://img.shields.io/badge/Status-Prototype-D49A36?style=for-the-badge)](#supported-recovery)

**Recover lost files from deleted partitions, accidental deletions, and interrupted writes.**

Documents, videos, archives, photos, code, and other files — on Windows and Linux.

[Download & install](#download--install) · [Quick start](#quick-start) · [Supported recovery](#supported-recovery) · [Help](#troubleshooting) · [Documentation](docs/README.md)

</div>

## Download & install

**[⬇ Windows (ZIP)](https://github.com/morbok/RecoverySuite/releases/latest/download/RecoverySuite-Windows-x64.zip)** · **[⬇ Ubuntu (DEB)](https://github.com/morbok/RecoverySuite/releases/latest/download/RecoverySuite-Ubuntu-amd64.deb)** · **[⬇ Linux Flatpak](https://github.com/morbok/RecoverySuite/releases/latest/download/RecoverySuite-x86_64.flatpak)** · [All files and checksums](https://github.com/morbok/RecoverySuite/releases/latest)

Direct downloads; no GitHub account needed. Every release is automatically installed and started in fresh Ubuntu, Fedora, Arch and CachyOS systems and on Windows.

### Windows

1. Download **[RecoverySuite-Windows-x64.zip](https://github.com/morbok/RecoverySuite/releases/latest/download/RecoverySuite-Windows-x64.zip)** and extract it (right-click → **Extract All**).
2. Install the [Microsoft Visual C++ x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe) if you have not already (most PCs have it).
3. Open the extracted folder → **bin** → double-click **RecoverySuite_GUI.exe**.

The app is not code-signed yet, so Windows SmartScreen may warn you: choose **More info → Run anyway**.

### Linux

Open a terminal and run the lines for your system.

**Ubuntu 24.04 or newer (also Linux Mint 22)**

```sh
curl -fLO https://github.com/morbok/RecoverySuite/releases/latest/download/RecoverySuite-Ubuntu-amd64.deb
sudo apt install ./RecoverySuite-Ubuntu-amd64.deb
```

Open **RecoverySuite** from the application menu. Older Ubuntu/Debian versions: use the Flatpak block below.

**Fedora, CachyOS, Arch Linux, Manjaro, EndeavourOS and others (Flatpak)**

Paste the whole block into a terminal. No GitHub account is needed; it works in bash, zsh and fish. It installs Flatpak if it is missing, downloads the latest `main` build, verifies it and installs it. Run it again to update.

```sh
bash -c '
set -e
if ! command -v flatpak >/dev/null; then
  if command -v pacman >/dev/null; then sudo pacman -S --needed flatpak
  elif command -v dnf >/dev/null; then sudo dnf install -y flatpak
  else sudo apt-get install -y flatpak; fi
fi
u=https://github.com/morbok/RecoverySuite/releases/download/linux-latest
cd "$(mktemp -d)"
curl -fLO "$u/RecoverySuite-x86_64.flatpak"
curl -fLO "$u/RecoverySuite-x86_64.flatpak.sha256"
sha256sum -c RecoverySuite-x86_64.flatpak.sha256
flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
flatpak install --user --reinstall ./RecoverySuite-x86_64.flatpak
'
```

Open **RecoverySuite** from your application menu, or run `flatpak run io.github.morbok.RecoverySuite`.

The first Flatpak install also downloads the shared KDE/Qt runtime (a few hundred MB, once). If Flatpak was just installed, **log out and back in once** so RecoverySuite appears in the application menu; `flatpak run io.github.morbok.RecoverySuite` works right away. More details: [Linux Flatpak guide](docs/FLATPAK.md).

### macOS

Not supported yet; there is no macOS installer.

<details>
<summary>Other downloads, checksums and build status</summary>

- **Linux archive:** [RecoverySuite-Linux-x86_64.tar.gz](https://github.com/morbok/RecoverySuite/releases/latest/download/RecoverySuite-Linux-x86_64.tar.gz). Extract it and open `usr/bin/RecoverySuite_GUI`; needs Ubuntu 24.04-compatible Qt 6 and libudev libraries.
- **Verify downloads:** `sha256sum -c SHA256SUMS --ignore-missing` with [SHA256SUMS](https://github.com/morbok/RecoverySuite/releases/latest/download/SHA256SUMS).
- **Latest development builds** (GitHub sign-in needed): the **Artifacts** section of a successful [Build and test run](https://github.com/morbok/RecoverySuite/actions/workflows/build.yml).
- **Code → Download ZIP** contains source code, not the ready-to-run app.
- This is an unsigned development prototype; physical failing-drive qualification remains pending.

</details>

## Quick start

### 1. Choose the affected drive

Connect the disk and select it in **Drives**, matching its capacity and device path. Choose **Use selected drive**.

**Use another physical disk for recovered files.** Linux source volumes must be unmounted; Windows source disks must already be offline. The active system disk is not a supported source.

If access is denied, choose **Authorize read-only access…** on Linux or **Open administrator window…** on Windows.

### 2. Search for lost data

Click **Search for lost data**. Leave deep signature search enabled for additional JPEG/PDF/ZIP candidates, or disable it for filesystem records only.

Have a disk image already? Choose **Open an existing disk image instead…**. Images are optional sector-by-sector source files; recovery is not limited to pictures.

### 3. Review what was found

Filter by filename, folder or extension. Highlight a candidate and choose **Inspect highlighted file…** for a bounded thumbnail or text/hex preview. Check the files you want to recover.

### 4. Recover your selected files

Choose an existing destination folder on another physical disk, then click **Recover selected files**. Existing output files are preserved; recovered bytes are read back and verified.

A successful copy verifies the export. It does not prove deleted contents were never overwritten, and a preview does not prove the entire file is intact.

### Pause or continue later

Choose **Cancel** to pause a scan, then **File → Save scan results…** to save a `.rscan` catalog on another disk. Reopen it using **File → Open saved scan…**, then **File → Continue interrupted scan**. Keep the original source available at the same path. A catalog stores results and progress, not the recovered file contents.

### If the disk has read errors

Use **File → Rescue drive to image (logs unreadable sectors)…** to copy readable sectors to another disk. Keep the image and its `.rescue.json` report together. **File → Continue interrupted rescue…** resumes verified checkpoints.

Unreadable sectors become explicitly reported zero-filled gaps. Rescue cannot recreate missing data or guarantee a timeout when the operating system stalls. See the [rescue guide](docs/USER_GUIDE.md#rescue-a-disk-with-read-errors) before use.

## Features

- **Recover general files** from supported FAT, exFAT, NTFS and ext4 records.
- **Find lost partitions** when recognizable filesystem metadata survives.
- **Review before saving** with search, filters, file selection and bounded previews.
- **Save scan progress** and continue later with the same source.
- **Rescue readable sectors** to an image, with reported gaps and checkpoint resume.
- **Keep source access read-only** and recover selected files to another physical drive.
- **Run locally** — no API keys, subscription, or cloud account needed.

## Supported recovery

Filesystem recovery works with general file contents, regardless of extension. Deep signature search has a narrower list of supported formats.

| Source / method | Implemented behavior | Main limits |
| --- | --- | --- |
| FAT12/16/32 | Supported existing/deleted file candidates and folder reconstruction | Deleted chains are uncertain; bounded cluster analysis, automatic streaming up to 2 GiB |
| exFAT 1.0 | Single-FAT files/folders, retained deleted entries, checked backup boot fallback | No TexFAT; surviving valid geometry/allocation metadata required |
| NTFS | Bounded supported MFT/file reconstruction, including supported deleted candidates | No encrypted/compressed streams or unsupported attribute layouts |
| ext4 | Retained allocated files, extent trees, sparse ranges and checked indexed directories | No deleted-inode recovery or journal replay |
| Lost partitions | Discover recognizable surviving filesystem metadata without partition entries | Cannot reconstruct every destroyed boot region/superblock |
| Signature search | JPEG, PDF and ZIP candidates | Up to 16 MiB per candidate; arbitrary fragmented carving is unsupported |

Current scan bounds include **10,000 candidates**, **128 volumes**, and **up to 2 GiB per supported streamed file**, with smaller parser-specific limits. Scan details explain skipped or partial records.

Overwritten, unwritten, or SSD TRIM-discarded bytes cannot be recreated. Unsupported filesystems, physical failures, encrypted/compressed content and heavily damaged metadata can prevent recovery. See [product scope](docs/PRODUCT_SCOPE.md) for exact boundaries.

## Troubleshooting

| Message or situation | Next step |
| --- | --- |
| Source mounted / busy / online | Prepare the disk outside RecoverySuite, then refresh. Do not use the active OS disk. |
| Access denied | Use the authorization action. On Linux, check UDisks2 and the desktop authentication agent. |
| Destination rejected / file already exists | Choose another physical disk and a new output name. Existing data is preserved. |
| Saved scan rejected | Reconnect the same source at the same path, or start a new scan. |
| No candidates / partial results | Read scan details. Metadata may be unsupported, overwritten or unreadable. A rescue image can preserve readable sectors. |

The [complete user guide](docs/USER_GUIDE.md) covers scanning, previews, saved catalogs, rescue, and error handling.

## Build and validation

For source builds, see [contributing](CONTRIBUTING.md). CMake 3.20+, C++20 and Qt6 are required.

CI runs Windows Release, Linux Debug/Release, 31 CTest executables per configuration, bounded ASan/UBSan parser fuzzing, package checks, and owned disposable loop/VHD/device-error fixtures. The combined prototype is produced only after its required build jobs pass. A separate **Credential safety** workflow scans available Git history for suspected secrets.

Synthetic CI success does not establish physical-hardware qualification. See [release acceptance](docs/RELEASE_ACCEPTANCE.md) and [release QA](docs/RELEASE_QA.md).

## Repository guide

| Location | Purpose |
| --- | --- |
| `src/` | Application, GUI/CLI, disk access and recovery implementation |
| `include/` | Public partition interfaces |
| `tests/` | Automated tests and parser fuzz harness |
| `scripts/` | CI packaging, disposable-device fixtures and credential checks |
| `cmake/`, `packaging/` | Build packaging and desktop assets |
| `docs/` | [Documentation index](docs/README.md), user guide, scope and development records |
| `.github/`, `.githooks/` | CI workflows and opt-in contributor commit protection |

## Privacy, security and license

**No API keys, cloud accounts or paid services are required for recovery.** Keep credentials, private configuration, disk images, recovered files, scan catalogs and rescue reports outside Git. Never attach real disk data or credentials to public issues. See [security guidance](SECURITY.md).

RecoverySuite's own code is [MIT licensed](LICENSE). Bundled dependencies retain their respective licenses and [notices](docs/THIRD_PARTY_NOTICES.md).
