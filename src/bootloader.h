#ifndef BOOTLOADER_H
#define BOOTLOADER_H

#include <stdbool.h>

// The "uboot" partition (mtd0): the SPL the boot ROM loads, and U-Boot.
//
// Zee's bootloader (uboot/ in the tree) is told from HiBy's by the string
// "ota:fastboot", the fastboot request its SPL and U-Boot both look for
// (device.h); the stock loader has no fastboot at all. Without it, "Reboot to
// fastboot" would just start the system, so the menu offers it only with
// Zee's bootloader, and otherwise offers to install it (on the models where
// that is allowed, model.h) from the microSD card: the recovery carries no
// bootloader. The card's top folder must hold the release zip build_uboot.sh
// makes, u-boot-hiby_<model>.zip; its u-boot-hiby_<model>.bin (the image
// with the partition table of partitions/<model>.txt) is taken.
//
// The install, on a worker thread:
//   1. the image from the zip: its size and CRC32 as the zip records them
//      (checked here: busybox unzip only checks compressed entries), SPL
//      header magic, fits the partition, its partition table area blank or
//      one of the bundled tables (below)
//   2. the partition as it is: read whole; refused unless it has a partition
//      table ("nand" at 0x5800) and no bad block
//   3. the player's table (0x5800-0x5bff) is checked against the ones
//      in the recovery root fs (BOOTLOADER_DIR/partition-table.bin, from
//      partitions/<model>.txt, and partition-table-<variant>.bin, from
//      partitions/<model>-<variant>.txt, each with its .md5); the first
//      that matches is taken: the same partitions in the same order and
//      places, or nothing is written (parttable.h). The R1's
//      firmware 2.0 table, with "rootfs" twice, gets entry 4 renamed
//      "rootfs2", as it was before 2.0 and is on the R3 Pro II. The image
//      gets that table copied in, so the table is never replaced by a guess
//   4. a copy of the old partition goes to the card (uboot-backup-N.bin)
//      when one can be mounted
//   5. erase, write, read back and compare; on a mismatch written once more;
//      if that fails too the old bytes are written back and verified
//
// The boot ROM has no fallback: a partition without a working SPL can only
// be fixed with Ingenic's USB boot mode, hence the checks and step 5.

#define BOOTLOADER_DIR "/usr/share/zees-recovery"

// Reads the partition (once; again after an install).
bool bootloader_is_zees(void);
// This model may install it and the recovery has the table to check against.
bool bootloader_can_install(void);
// The zip is on the card's top folder (mounts the card if needed).
bool bootloader_on_card(void);
// u-boot-hiby_<model>.zip
const char *bootloader_zip_name(void);

typedef enum {
	BL_IDLE = 0,
	BL_RUNNING,
	BL_DONE,
	BL_FAILED,	   // nothing changed, or the old loader was put back and verified
	BL_FAILED_BAD, // the partition could not be made to match either: do not power off
} bl_state_t;

typedef struct {
	bl_state_t state;
	char phase[64];
	char message[256];
} bl_status_t;

int bootloader_install_start(void);
void bootloader_get(bl_status_t *out);

#endif /* BOOTLOADER_H */
