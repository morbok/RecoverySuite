#!/usr/bin/env bash
# RecoverySuite end-to-end self-test.
#
# Builds throwaway disk images, writes known files, deletes some of them, then
# asks RecoverySuite to find and recover them through a read-only loop device
# and compares SHA-256 hashes with the originals.
#
# Safety:
#   * Every disk used here is a file created inside a fresh temporary folder.
#   * Recovery reads only from read-only loop devices attached to those files.
#   * No existing host disk, partition or mount is ever selected or modified.
#   * Run it in a disposable VM/container, never on a workstation that holds
#     data you care about (it needs root for loop devices and mounts).
#
# Usage: sudo scripts/selftest_e2e.sh <path-to-RecoverySuite_CLI>
# Needs: losetup, mkfs.vfat + mtools, mkfs.exfat + exfat-fuse,
#        mkntfs + ntfs-3g, mkfs.ext4, sfdisk, python3, sha256sum.
# Missing tools make the matching case SKIP rather than FAIL.
set -uo pipefail

cli=$(realpath "${1:?usage: selftest_e2e.sh <RecoverySuite_CLI>}")
[[ $(id -u) == 0 ]] || { echo 'Run as root (loop devices and mounts are required).' >&2; exit 2; }

work=$(mktemp -d -t rs-selftest.XXXXXX)
loops=()
mounts=()
pass=0 fail=0 skip=0
cleanup() {
    for m in "${mounts[@]}"; do umount "$m" 2>/dev/null || fusermount -u "$m" 2>/dev/null; done
    for l in "${loops[@]}"; do losetup -d "$l" 2>/dev/null; done
    rm -rf -- "$work"
}
trap cleanup EXIT

ok()   { echo "  PASS  $*"; pass=$((pass+1)); }
bad()  { echo "  FAIL  $*"; fail=$((fail+1)); }
skp()  { echo "  SKIP  $*"; skip=$((skip+1)); }
have() { command -v "$1" >/dev/null 2>&1; }
rand() { head -c "$2" /dev/urandom > "$1"; }
sha()  { sha256sum "$1" | cut -d' ' -f1; }

# Sets $loopdev. Not called in $(...), so the parent shell remembers the device for cleanup.
attach_ro() { loopdev=$(losetup --find --show --read-only "$1") || return 1; loops+=("$loopdev"); }
detach()    { losetup -d "$1"; local keep=(); for l in "${loops[@]}"; do [[ $l != "$1" ]] && keep+=("$l"); done; loops=("${keep[@]}"); }
mount_rw()  { mkdir -p "$2"; mount "${@:3}" "$1" "$2" && mounts+=("$2"); }
unmount()   { sync; umount "$1" 2>/dev/null || fusermount -u "$1"; local keep=(); for m in "${mounts[@]}"; do [[ $m != "$1" ]] && keep+=("$m"); done; mounts=("${keep[@]}"); }

# scan_list <device> -> candidate lines "path<TAB>size<TAB>confidence"
scan_list() { "$cli" scan "$1" 2>/dev/null | grep -P '\t'; }

# expect_recovered <label> <image> <grep-pattern> <expected-sha256>
expect_recovered() {
    local label=$1 image=$2 pattern=$3 want=$4 dev sel out got before
    before=$(sha "$image")
    attach_ro "$image" || { bad "$label: could not attach loop device"; return; }
    dev=$loopdev
    sel=$(scan_list "$dev" | grep -iE "$pattern" | head -1 | cut -f1)
    if [[ -z $sel ]]; then
        bad "$label: no scan candidate matched /$pattern/"; scan_list "$dev" | sed 's/^/        /'; detach "$dev"; return
    fi
    out=$(mktemp -d -p "$work" out.XXXX)
    if ! "$cli" device recover "$dev" --output "$out" --select "$sel" >/dev/null 2>&1; then
        bad "$label: recover command failed for $sel"; detach "$dev"; return
    fi
    detach "$dev"
    got=$(find "$out" -type f -print0 | xargs -0 -r sha256sum | cut -d' ' -f1 | head -1)
    if [[ $got == "$want" ]]; then ok "$label ($sel)"; else bad "$label: hash mismatch for $sel"; fi
    [[ $(sha "$image") == "$before" ]] || bad "$label: SOURCE IMAGE CHANGED during recovery"
}

cd "$work"
echo "RecoverySuite self-test in $work"
echo "CLI: $cli"

# ---------------------------------------------------------------- FAT32
echo '[FAT32] existing + deleted files'
if have mkfs.vfat && have mcopy; then
    truncate -s 64M fat.img && mkfs.vfat -F 32 fat.img >/dev/null
    rand keep.bin 300000; rand gone.bin 700000; echo 'merhaba dunya' > note.txt
    mmd -i fat.img ::/docs
    mcopy -i fat.img keep.bin ::/ && mcopy -i fat.img note.txt ::/docs/ && mcopy -i fat.img gone.bin ::/
    mdel -i fat.img ::/gone.bin
    expect_recovered 'FAT32 existing file' fat.img 'Existing/KEEP\.BIN' "$(sha keep.bin)"
    expect_recovered 'FAT32 nested file'   fat.img 'DOCS/NOTE\.TXT'     "$(sha note.txt)"
    expect_recovered 'FAT32 deleted file'  fat.img 'Deleted/.*ONE\.BIN' "$(sha gone.bin)"
else skp 'FAT32 (mkfs.vfat/mtools missing)'; fi

# ---------------------------------------------------------------- exFAT
echo '[exFAT] existing + deleted files'
if have mkfs.exfat && { have mount.exfat-fuse || have mount.exfat; }; then
    truncate -s 64M exfat.img && mkfs.exfat exfat.img >/dev/null
    rand ex_keep.bin 400000; rand ex_gone.bin 250000
    l=$(losetup --find --show exfat.img); loops+=("$l")
    if mount_rw "$l" mnt_exfat -t exfat 2>/dev/null || mount_rw "$l" mnt_exfat -t fuseblk.exfat 2>/dev/null \
       || { mkdir -p mnt_exfat; mount.exfat-fuse "$l" mnt_exfat >/dev/null 2>&1 && mounts+=(mnt_exfat); }; then
        mkdir mnt_exfat/photos; cp ex_keep.bin mnt_exfat/photos/keep.bin; cp ex_gone.bin mnt_exfat/gone.bin
        sync; rm mnt_exfat/gone.bin; unmount mnt_exfat; detach "$l"
        expect_recovered 'exFAT existing file' exfat.img 'photos/keep\.bin' "$(sha ex_keep.bin)"
        expect_recovered 'exFAT deleted file'  exfat.img 'gone\.bin'        "$(sha ex_gone.bin)"
    else detach "$l"; skp 'exFAT (could not mount for population)'; fi
else skp 'exFAT (mkfs.exfat/exfat-fuse missing)'; fi

# ---------------------------------------------------------------- NTFS
echo '[NTFS] resident, nonresident and deleted files'
if have mkntfs && have ntfs-3g; then
    truncate -s 64M ntfs.img && mkntfs -q -F -f ntfs.img >/dev/null 2>&1
    echo 'kucuk dosya' > nt_small.txt; rand nt_big.bin 900000; rand nt_gone.bin 350000
    mkdir -p mnt_ntfs
    if ntfs-3g ntfs.img mnt_ntfs 2>/dev/null; then
        mounts+=(mnt_ntfs)
        mkdir mnt_ntfs/Belgeler; cp nt_small.txt mnt_ntfs/small.txt; cp nt_big.bin mnt_ntfs/Belgeler/big.bin
        cp nt_gone.bin mnt_ntfs/gone.bin; sync; rm mnt_ntfs/gone.bin; unmount mnt_ntfs
        expect_recovered 'NTFS resident file'    ntfs.img 'small\.txt'        "$(sha nt_small.txt)"
        expect_recovered 'NTFS nonresident file' ntfs.img 'Belgeler/big\.bin' "$(sha nt_big.bin)"
        expect_recovered 'NTFS deleted file'     ntfs.img 'gone\.bin'         "$(sha nt_gone.bin)"
    else skp 'NTFS (ntfs-3g mount failed)'; fi
else skp 'NTFS (mkntfs/ntfs-3g missing)'; fi

# ---------------------------------------------------------------- ext4
echo '[ext4] retained files (deleted-inode recovery is out of scope)'
if have mkfs.ext4 && grep -qw ext4 /proc/filesystems; then
    truncate -s 64M ext4.img && mkfs.ext4 -q -F ext4.img
    rand e_keep.bin 1500000; echo 'ext4 notu' > e_note.txt
    l=$(losetup --find --show ext4.img); loops+=("$l")
    if mount_rw "$l" mnt_ext4 -t ext4; then
        mkdir -p mnt_ext4/proje/alt; cp e_keep.bin mnt_ext4/proje/keep.bin; cp e_note.txt mnt_ext4/proje/alt/note.txt
        unmount mnt_ext4; detach "$l"
        expect_recovered 'ext4 large file'  ext4.img 'proje/keep\.bin'     "$(sha e_keep.bin)"
        expect_recovered 'ext4 nested file' ext4.img 'proje/alt/note\.txt' "$(sha e_note.txt)"
    else detach "$l"; skp 'ext4 (mount failed)'; fi
else skp 'ext4 (mkfs.ext4 or kernel ext4 missing)'; fi

# ---------------------------------------------------------------- lost partition
echo '[Lost partition] FAT32 volume after the partition table is wiped'
if have sfdisk && have mkfs.vfat && have mcopy; then
    truncate -s 96M lost.img
    printf 'label: dos\nstart=2048, size=131072, type=c\n' | sfdisk -q lost.img >/dev/null
    truncate -s 64M part.img && mkfs.vfat -F 32 part.img >/dev/null
    rand lp.bin 200000; mcopy -i part.img lp.bin ::/LOSTPART.BIN
    dd if=part.img of=lost.img bs=512 seek=2048 conv=notrunc status=none
    dd if=/dev/zero of=lost.img bs=512 count=1 conv=notrunc status=none   # wipe MBR
    expect_recovered 'Lost partition file' lost.img 'LOSTPART\.BIN' "$(sha lp.bin)"
else skp 'Lost partition (sfdisk/mkfs.vfat missing)'; fi

# ---------------------------------------------------------------- signatures
echo '[Signature search] JPEG and PDF in unallocated space'
truncate -s 16M raw.img
python3 - raw.img <<'PY'
import sys, os
jpg = b'\xff\xd8\xff\xe0' + b'\x00\x10JFIF\x00' + os.urandom(20000).replace(b'\xff\xd9', b'\x00\x00') + b'\xff\xd9'
pdf = b'%PDF-1.4\n' + os.urandom(15000).replace(b'%%EOF', b'xxxxx') + b'\n%%EOF\n'
open('sig.jpg','wb').write(jpg); open('sig.pdf','wb').write(pdf)
with open(sys.argv[1], 'r+b') as d:
    d.seek(1 * 1024 * 1024); d.write(jpg)
    d.seek(5 * 1024 * 1024); d.write(pdf)
PY
expect_recovered 'JPEG signature' raw.img '\.jpg' "$(sha sig.jpg)"
expect_recovered 'PDF signature'  raw.img '\.pdf' "$(sha sig.pdf)"

# ---------------------------------------------------------------- safety
echo '[Safety] guard rails'
if [[ -f fat.img ]]; then
    guard_img=fat.img guard_fs=vfat
    if [[ -f ext4.img ]] && grep -qw ext4 /proc/filesystems; then guard_img=ext4.img guard_fs=ext4; fi
    l=$(losetup --find --show "$guard_img"); loops+=("$l")
    mount_rw "$l" mnt_guard -t "$guard_fs" -o ro 2>/dev/null
    if mountpoint -q mnt_guard; then
        if "$cli" device recover "$l" --output "$work" --select x >/dev/null 2>&1; then bad 'Mounted source accepted'
        else ok "Mounted source refused ($guard_fs)"; fi
        unmount mnt_guard
    else skp 'Mounted-source refusal (could not mount a fixture here)'; fi
    detach "$l"

    attach_ro fat.img; dev=$loopdev; sel=$(scan_list "$dev" | grep -i 'KEEP\.BIN' | cut -f1)
    out=$(mktemp -d -p "$work" noover.XXXX); mkdir -p "$out/$(dirname "$sel")"
    echo 'onceki veri' > "$out/$sel"; before=$(sha "$out/$sel")
    "$cli" device recover "$dev" --output "$out" --select "$sel" >/dev/null 2>&1
    [[ $(sha "$out/$sel") == "$before" ]] && ok 'Existing output file not overwritten' || bad 'Existing output file was overwritten'
    detach "$dev"

    attach_ro fat.img; dev=$loopdev
    if "$cli" device recover "$dev" --output "$work/out-$$" --select "$sel" >/dev/null 2>&1; then bad 'Missing output folder accepted'
    else ok 'Missing output folder refused'; fi
    if "$cli" device recover "$dev" --output "$work" --select 'not/a/real/candidate' >/dev/null 2>&1; then bad 'Unknown selection accepted'
    else ok 'Unknown selection refused'; fi
    detach "$dev"
fi

echo
echo "Self-test summary: $pass passed, $fail failed, $skip skipped"
[[ $fail == 0 ]]
