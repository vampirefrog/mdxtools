#include "midi_timer_driver.h"
#include "mdx.h"

/*
 * The MDX tick is OPM timer B: one tick lasts 512 * (256 - tempo) / OPM_CLOCK
 * seconds. A MIDI set_tempo meta event wants microseconds per quarter note, so
 * scale that by ticks_per_quarter_note; at 96 ticks/quarter and a 4MHz OPM this
 * is 12288 * (256 - tempo).
 *
 * Both constants were fixed by measurement against mdx2pcm, which drives the
 * same mdx_driver through the OPM emulator: the tick rate at the default tempo
 * byte 216 is 195.2Hz, and 96 ticks/quarter is what turns that into the 120 BPM
 * that mdx_driver_init() documents as its default. Note that timer.c's
 * timer_set_opm_tempo() uses 1024 rather than 512 for the same quantity; the
 * factor of two is absorbed elsewhere on the PCM path.
 */
static void midi_timer_driver_set_opm_tempo(struct timer_driver *driver, int opm_tempo) {
	struct midi_timer_driver *d = (struct midi_timer_driver *)driver;

	if(!d->midi_file || d->midi_file->num_tracks < 1) return;
	if(opm_tempo == d->last_opm_tempo) return;
	d->last_opm_tempo = opm_tempo;

	uint32_t us_per_quarter = (uint32_t)(
		(int64_t)d->ticks_per_quarter_note * 512 * (256 - opm_tempo) * 1000000 / OPM_CLOCK
	);
	midi_track_write_tempo(&d->midi_file->tracks[0], d->ticks, us_per_quarter);
	d->ticks = 0;
}

int midi_timer_driver_init(struct midi_timer_driver *driver, struct midi_file *midi_file) {
	timer_driver_init(&driver->timer_driver);
	/* Must match the division passed to midi_file_init() in mdx2midi.c.
	 * 96 (not 48) is what makes the driver's default tempo byte 216 come out
	 * at its documented 120 BPM -- see bpm_tempo in mdx_driver_init(). */
	driver->ticks_per_quarter_note = 96;
	driver->midi_file = midi_file;
	driver->ticks = 0;
	driver->last_opm_tempo = -1;
	driver->timer_driver.set_opm_tempo = midi_timer_driver_set_opm_tempo;
	return 0;
}

void midi_timer_driver_deinit(struct midi_timer_driver *driver) {
}

int midi_timer_driver_tick(struct midi_timer_driver *driver) {
	driver->ticks++;
	if(!driver->timer_driver.tick) return -1;
	driver->timer_driver.tick(&driver->timer_driver, driver->timer_driver.data_ptr);
	return 0;
}

void midi_timer_driver_end(struct midi_timer_driver *driver) {
	if(!driver->midi_file || driver->midi_file->num_tracks < 1) return;
	midi_track_write_track_end(&driver->midi_file->tracks[0], driver->ticks);
	driver->ticks = 0;
}
