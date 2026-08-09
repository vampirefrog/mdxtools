#ifndef MIDI_TIMER_DRIVER_H_
#define MIDI_TIMER_DRIVER_H_

#include "timer_driver.h"
#include "midilib/midi_file.h"

struct midi_timer_driver {
	struct timer_driver timer_driver;
	int ticks_per_quarter_note;
	struct midi_file *midi_file; /* tempo meta events go on track 0 */
	int ticks;                   /* ticks pending since last write to track 0 */
	int last_opm_tempo;
};
int midi_timer_driver_init(struct midi_timer_driver *driver, struct midi_file *midi_file);
void midi_timer_driver_deinit(struct midi_timer_driver *driver);
int midi_timer_driver_tick(struct midi_timer_driver *driver);
void midi_timer_driver_end(struct midi_timer_driver *driver);

#endif /* MIDI_TIMER_DRIVER_H_ */
