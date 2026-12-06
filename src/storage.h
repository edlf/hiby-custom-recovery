#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include <stddef.h>

// The microSD card. Nothing in the recovery mounts it at boot (mdev only
// handles USB sd[a-z], and sys_server mounts on request from the player), so
// it is mounted here, at SD_MOUNT.
//
// Always read-only: the card is only written while a backup is made (backup.h,
// and the copy of the old bootloader before "Install fastboot"), and those
// turn it writable with storage_set_writable() for as long as they write,
// then back.

#define SD_MOUNT "/tmp/mnt/sd"

// Whether a card is in: a /dev/mmcblk* node exists. Cheap, no mount.
bool storage_card_present(void);

// The card's capacity in bytes, from /sys/block/mmcblk*/size (the whole
// card, not the file system); -1 when there is no card or it cannot be read.
// Cheap, no mount.
long long storage_card_size(void);

// Mounts the card if it is not mounted yet, waiting up to timeout_s for it
// to appear. Fills `mnt` with where it is. 0 on success. Read-only: a card
// already mounted elsewhere (read-write) is remounted read-only.
int storage_mount(int timeout_s, char *mnt, size_t mnt_size);

// Remounts the mounted card read-write (true) or read-only (false). 0 on
// success; read-write is refused while storage_writes_blocked(). Going back
// to read-only syncs first; files open for writing must be closed by then.
int storage_set_writable(bool rw);

void storage_unmount(void);

// A card left dirty -- an exFAT or FAT volume that was not unmounted cleanly,
// which the player's system does after a power cut or a hang -- may have a
// damaged directory that makes the .upt files and backups on it unreadable.
// The user is asked at start-up whether to repair it (ui.h); this app only
// ever mounts the card read-only, so it cannot leave it dirty itself.

// True when the card holds an exFAT or FAT volume marked dirty, and there is
// an fsck for it. Waits up to timeout_s for the card's node. One 512-byte
// read; false for a card mounted by someone else.
bool storage_card_dirty(int timeout_s);

// Checks and repairs the card's exFAT or FAT volume with fsck.exfat or
// fsck.fat, dirty or not, unmounting it first. Blocks for as long as fsck
// takes, which can be minutes. 0 repaired or nothing wrong (which also lifts
// storage_block_writes()), 1 fsck could not repair it, -1 nothing was run (no
// card, another file system, no fsck, the card on USB).
int storage_repair(void);

// After a skipped repair: storage_set_writable(true) refuses, so nothing here
// writes to a card that may be damaged. A successful storage_repair() lifts it.
void storage_block_writes(bool block);
bool storage_writes_blocked(void);

// USB mass storage (device.h): the card goes to the PC. storage_export()
// unmounts it wherever it is mounted (0 when nothing is left mounted);
// while exported storage_mount() refuses, so nothing here writes to a card
// the PC is writing to. storage_card_disk() gives its whole-disk node
// (/dev/mmcblk0), NULL without a card.
int storage_export(void);
void storage_unexport(void);
bool storage_exported(void);
const char *storage_card_disk(void);

#endif /* STORAGE_H */
