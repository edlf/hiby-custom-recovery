// Zee's Recovery: replaces HiBy's /usr/bin/recoveryd on the recovery root fs
// (rootfs2), started by /etc/init.d/S92_03_start_recovery. See README.md.

#include "device.h"
#include "input.h"
#include "log.h"
#include "model.h"
#include "storage.h"
#include "style.h"
#include "ui.h"

#include "lvgl/lvgl.h"

#include <fcntl.h>
#include <signal.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#ifndef HOST_BUILD
#include <linux/fb.h>
#include <sys/ioctl.h>
#endif

const model_t g_model = MODEL_INIT;

static uint32_t tick_ms(void) {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

#ifdef HOST_BUILD
int sim_main(int argc, char **argv); // sim_platform.c
#else
// soc_fb (kernel module_drivers/hiby/common/soc_fb) shows nothing until a
// pan: unblanking only sets the controller up, and each FBIOPAN_DISPLAY
// points it at a frame (a descriptor that repeats it) and starts the fetch,
// flushing the CPU's write buffer first (the mapping is write-through). HiBy's
// logo app panned after its picture; LVGL's fbdev driver never pans. So
// after every redraw the frame LVGL draws into is panned to, as Sonix Player
// does: the one at the yoffset the screen info gave when /dev/fb0 was
// opened, which LVGL's driver takes too.
static int pan_fd = -1;
static struct fb_var_screeninfo pan_var;

static void pan_after_render(lv_event_t *e) {
	(void)e;
	static bool warned;
	if (ioctl(pan_fd, FBIOPAN_DISPLAY, &pan_var) != 0 && !warned) {
		warned = true;
		LOG("fb: FBIOPAN_DISPLAY failed: the screen may stay black");
	}
}
#endif


int main(int argc, char **argv) {
	(void)argc;
	(void)argv;
	log_open();
	LOG("Zee's Recovery %s for the %s", ZEES_RECOVERY_VERSION, g_model.name);
	// A popen()ed writer that dies must not take this process with it.
	signal(SIGPIPE, SIG_IGN);
	device_leds_purple();

	lv_init();
	lv_tick_set_cb(tick_ms);

#ifdef HOST_BUILD
	return sim_main(argc, argv);
#else

	// S11jpeg_display_shell shows the logo and lights the backlight in the
	// background; the panel may not be there yet.
	for (int i = 0; i < 100 && access("/dev/fb0", F_OK) != 0; i++) {
		usleep(50 * 1000);
	}
	lv_display_t *disp = lv_linux_fbdev_create();
	if (!disp || lv_linux_fbdev_set_file(disp, "/dev/fb0") != LV_RESULT_OK) {
		LOG("no framebuffer, giving up");
		return 1;
	}
	pan_fd = open("/dev/fb0", O_RDWR);
	if (pan_fd >= 0 && ioctl(pan_fd, FBIOGET_VSCREENINFO, &pan_var) == 0) {
		lv_display_add_event_cb(disp, pan_after_render, LV_EVENT_RENDER_READY, NULL);
	} else {
		LOG("fb: cannot read the screen info for the pan: the screen may stay black");
	}
	int32_t w = lv_display_get_horizontal_resolution(disp), h = lv_display_get_vertical_resolution(disp);
	LOG("display %dx%d", (int)w, (int)h);
	if (w != g_model.panel_w || h != g_model.panel_h) {
		LOG("warning: the %s's panel is %dx%d: wrong model build?", g_model.name, g_model.panel_w, g_model.panel_h);
	}

	style_init();
	lv_indev_t *keys = input_init(disp);
	// A card left dirty is asked about by the first page (ui.c).
	ui_init(disp, keys);
	// No boot logo lights the panel any more (pack_recovery.sh): the
	// backlight comes on once the menu is on the screen (drawn and panned
	// to), after the 100 ms the R1's LG35583 wants, as the stock logo
	// script waited.
	lv_refr_now(disp);
	usleep(100 * 1000);
	device_backlight_on();

	for (;;) {
		uint32_t idle = lv_timer_handler();
		if (idle > 20) {
			idle = 20;
		}
		usleep(idle * 1000);
	}
#endif
}
