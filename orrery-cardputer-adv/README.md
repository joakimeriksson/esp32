# ORRERY on the M5Stack Cardputer ADV

[ORRERY](https://github.com/joakimeriksson/orrery-fm1), the seventies' synths of a Jarre record playing together (strings,
two ARP 2600s, Mini Pops drums, an effects box, tape echo, reverb, a sequencer), on M5Stack's Cardputer ADV: ESP32-S3
at 240 MHz, 8 MB flash, no PSRAM, a 240x135 screen, 56 keys, an ES8311 codec with a speaker and a headphone jack.

The module is orrery-fm1's own, but for one faster line in two engines (`orrery.patch`), in `orrery/` (`./take.sh` copies it in again; `orrery/UPSTREAM` says which
commit). What is written here is a host for fm1-dock's module interface (`hb_module.h`) in the dock's place.
[ORRERY's manual](https://github.com/joakimeriksson/orrery-fm1/blob/main/MANUAL.md) holds, with the keys below.

**Not yet run on a real Cardputer ADV.** To check there: the sound, the screen's colours and position, every key, SAVE over
a power cycle, and the CPU load on the G0 page. It runs in esp32sim (below); the pins and the codec's and the panel's settings
are those of M5Unified and M5GFX.

## The keys

G0, the button on the edge, shows this map and the CPU load; again, the planets; again, the page.

**The planets.** After a minute without a key the screen shows a clockwork orrery (`main/saver.c`) while the band plays
on; its sun swells with the sound. Any key brings the page back, and does what it always does.

| keys | |
| --- | --- |
| `Z` .. `/`, the row above for the black keys | the piano, F3 to A#4 |
| `I` .. `\`, with `9` `0` `=` for the black keys | it goes on, B4 to G5 |
| `1`/`Q` `2`/`W` `3`/`E` `4`/`R` | KNOB1 to KNOB4, up / down (held: they turn on) |
| `5`/`T`, `6`/`Y`, `7`/`U` | SELECT, ALGORITHM, PRESETS (the setup) |
| `Tab` `Fn` `Shift` `A` | the STRINGS, LEAD, BASS, DRUMS pages (EDIT, GLO, ENV, LFO) |
| `Ctrl` `Opt` | SEQ, FX (held, with KNOB1..4, as on the FM-1) |
| `Space` `Enter` `Alt` `8` `` ` `` | PLAY, SEL, REC, ARP, SAVE |
| `-` `Del` | OCT-, OCT+ |
| `G` `K` | volume down, up |

## Build

ESP-IDF v5.5.4, no other components:

    idf.py build
    idf.py -p PORT flash monitor

or without installing it: `docker run --rm -v "$PWD":/project -w /project espressif/idf:v5.5.4 idf.py build`. If the
board does not answer the flasher, hold G0 while it is plugged in or reset.

`./install.sh` installs that build after saving the board's whole 8 MB flash to `~/cardputer-backup/`; if the backup is
not complete it writes nothing. `./install.sh restore BACKUP.bin` puts a backup back. It needs Python 3, and fetches
esptool into a folder of its own.

**The Cardputer Mesh Kit** is a Cardputer ADV with the Cap LoRa-1262 on it, and comes with Meshtastic, which ORRERY
replaces: use `./install.sh`. The cap can stay on. Its radio and GPS are on pins 3 to 6, 13 to 15, 39 and 40, none of them
used here, and its I/O expander shares the I2C bus (8, 9) with the keyboard and the codec.

## How it fits

- **Tasks.** The module expects render() to interrupt everything else on one core, and a second core to lend jobs to. So
  audio and the UI share core 1, audio the higher priority, and core 0 does the jobs; `job_wait()` spins, so the UI
  never runs in the middle of a block.
- **RAM.** ORRERY's state is 208 KB of the chip's internal RAM. The screen's 32 KB (palette indices) are on the heap, in
  pieces. About 100 KB are free when it runs. There is no room to add Wi-Fi without giving something up.
- **Screen.** The module draws for 240x240. `gfx.c` scales the positions and draws the text anew in a 5x7 font, so nothing
  is resampled.
- **Sound.** 44.1 kHz, 256-frame blocks, three of them queued (17 ms). Mono: the ES8311 has one DAC.
- **Load.** In esp32sim, 27 to 43 % of a block over the sixteen setups with a chord held, 51 % at the worst. It counts an
  instruction as a cycle and knows no cache misses, so the chip will take more; the G0 page and the console say how much.
- **Saving.** SAVE writes to NVS at once, and the sound stops for it, as on the FM-1. The settings the module keeps by
  itself are written once nothing has sounded for half a second: switched off while it plays, the last changes are lost.

Not here: MIDI (USB or BLE), the microSD card, the motion sensor, the battery's level, key lights.

## Test

`test/run.sh` runs the module behind the real key map on the computer and draws every page to `test/out/*.png`.
`test/sim.sh PATH/TO/esp32sim` runs the firmware itself on esp32sim's Cardputer ADV, played live from a web page with the
computer's keyboard or by clicking its keys. `test/orrery-help.js` puts the instructions on that page.

GPL-3.0-only, as ORRERY ([LICENSE](LICENSE), [orrery/LICENSING.md](orrery/LICENSING.md)); the 5x7 font is Adafruit's, BSD
(`main/font5x7.h`).
