# Zee's Recovery

A replacement for HiBy's recovery app (`recoveryd`). It installs firmware
from the microSD card, backs up and restores the flash, does factory resets,
and can install a custom bootloader for USB fastboot support (no more cloner).

It's a small LVGL app, controlled by touch or the side keys.

<p>
  <img src="assets/screenshots/main.png" width="160" alt="Main menu">
  <img src="assets/screenshots/install.png" width="160" alt="Install confirmation">
  <img src="assets/screenshots/update-done.png" width="160" alt="Update installed and verified">
  <img src="assets/screenshots/advanced.png" width="160" alt="Advanced menu">
  <img src="assets/screenshots/backup.png" width="160" alt="Back up partitions">
</p>

For internals, build details and the PC simulator, see
[ADVANCED.md](ADVANCED.md).

## Entering the recovery

Hold **Volume up** while powering on. It also starts automatically when the
player installs an update, or after `fastboot reboot recovery`.

## Controls

| Key | Action |
|---|---|
| Volume up / down | move |
| Play/Pause | select |
| Power | back |
| Next (R1) | move down |

## Menu

| Main menu | |
|---|---|
| Install r1.upt | installs `<model>.upt` (e.g. `r1.upt`, `r3proii.upt`) from the top folder of the card |
| Factory reset | erases `/data`, optionally keeping the music library |
| Advanced | more options, below |
| Reboot to system | |
| Power off | |

| Advanced | |
|---|---|
| Choose file on card | pick any `.upt` file on the card |
| Back up partitions | copies the whole flash to a `zees-backup-*` folder on the card |
| Restore backup | writes partitions back from a backup; you pick which (the bootloader only after a warning) |
| Reboot to fastboot | only with Zee's bootloader |
| Install fastboot | installs Zee's bootloader from the card (shown while HiBy's is installed), [below](#installing-fastboot) |
| Wipe OTA partition | erases the `ota` partition (boot record, fastboot request, boot logo choice); the player then starts the system |
| Start ADB | |

Good to know:

- The card is read-only, except while a backup is being written.
- Updates are refused below 20% battery unless the player is charging.
- A package with no compatibility record is refused, but if its system is
  for your player you're offered **Install anyway**.
- After a successful update the player restarts into the system after 5 s;
  **Back** stays in the recovery.
- Every update is verified after writing. If it fails, the player keeps
  starting the recovery instead of a broken system.

## Installing fastboot

The recovery carries no bootloader. Copy `u-boot-hiby_<model>.zip` (from
`output/<model>/`, made by `build_uboot.sh`) to the top folder of the
microSD card, as it is, then pick **Advanced → Install fastboot**. Only
`u-boot-hiby_<model>.bin` inside it is used, and it is checked against the
zip's size and CRC32 before anything is written. The bootloader being
replaced is saved on the card.

## The charger

The recovery runs the Sonix 6.6 kernel, so while it runs the charger has
that kernel's own settings (its device tree), not the ones Sonix Player sets
on the main system: the player's charge limit does not apply in the
recovery. It touches nothing of the main system's.

## Building

From the top of sonix-tree:

```sh
./build_recovery.sh r1              # R1 (both players without a name)
./build_recovery.sh --no-uboot r1   # without building U-Boot
```

It builds the 6.6 kernel (kernel2) and a small Buildroot root fs (rootfs2)
with the app in it. Nothing comes from HiBy's firmware: no NAND dump or
`.upt` is needed. The first build makes the firmware's Buildroot toolchain,
which takes a while.

The output is:

- `output/<model>/kernel2-recovery.xImage`
- `output/<model>/rootfs2-recovery.squashfs`

## Flashing

Start Zee's bootloader in fastboot (hold **Volume down** at power-on), then
flash **both** files together (`./flash_recovery.sh` does it):

```sh
fastboot flash kernel2 output/r1/kernel2-recovery.xImage
fastboot flash rootfs2 output/r1/rootfs2-recovery.squashfs
fastboot reboot recovery
```

To go back to the stock recovery, flash your dump the same way:
`~/r1-mtd/mtd3` to kernel2 and `~/r1-mtd/mtd4` to rootfs2.

## On the player

| | |
|---|---|
| App | `/usr/bin/zees_recovery` |
| Data | `/usr/share/zees-recovery/` |
| Log | `/tmp/zees_recovery.log` |
