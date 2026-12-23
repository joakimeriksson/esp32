/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MD_BAND_H
#define MD_BAND_H
#include "module/seq.h"

/* ORRERY' four parts as sequencer patterns (M3-04). The engines' own sequencers stay off:
 * the ARP 1601 sequences and the Mini Pops rhythms are converted here into editable patterns
 * for the one session clock, so the parts are synchronised by construction.
 *
 *   track 0 BASS    pattern k = the ARP sequence transposed for link k of its chain
 *   track 1 LEAD    empty (the keys and MIDI play it live); AMBIENT with phrase: a slow phrase on the chords' tones
 *                   (patterns 0/1 the two eight-bar halves, linked as the chords)
 *   track 2 CHORDS  pattern k = the chord of link k, held for the link's bars
 *   track 3 DRUMS   pattern 0 = the rhythm keys down, merged as the machine's diode matrix does
 *   track 4 FX      the effects box (electronic FX): the settings' effect sequence, up to sixteen events (a kit
 *                   sound locked on each one's step: MD_FX_KIT) in the home key's pentatonic; AMBIENT plays it over
 *                   its sixteen bars (patterns 0/1) under an optional run up each chord (the box's base sound),
 *                   BAND as one eight-bar pattern (not linked). The wind is its own layer, set by the module
 *
 * Moving from link to link is a next-bar pattern launch of tracks 0 and 2 (md_band_link_at says
 * which link a bar belongs to). Portable: no host, engine state or allocation. */

enum { MD_BAND_BASS, MD_BAND_LEAD, MD_BAND_CHORDS, MD_BAND_DRUMS, MD_BAND_FX };
enum { MD_BAND_CHORD_NONE, MD_BAND_CHORD_MIN, MD_BAND_CHORD_MAJ, MD_BAND_CHORD_MIN7, MD_BAND_CHORD_MAJ7,
       MD_BAND_CHORD_SUS2, MD_BAND_CHORD_SUS4, MD_BAND_CHORD_5TH, MD_BAND_CHORD_MIN9, MD_BAND_CHORD_ADD9, MD_BAND_CHORD_KINDS };
#define MD_BAND_LINKS 8u

#define MD_BAND_PHRASES 4u
/* The player's own sequences, on the lead track: four of sixteen steps (A..D, the lead's patterns 0..3), and a song:
 * up to sixteen slots, each one sequence played through once, round. A step is a byte: its key in the low seven
 * bits (0 a rest), bit 7 tied to the step before (the same key: held on, no new attack; another key: slid to). A
 * sequence's step is a sixteenth, an eighth or a quarter: it is one, two or four bars long. */
#define MD_BAND_SEQS 4u
#define MD_BAND_SEQ_STEPS 16u
#define MD_BAND_SONG_SLOTS 16u
#define MD_BAND_SEQ_TIE 0x80u
typedef struct { uint8_t root, kind; } md_band_chord_t;   /* root 0..11, kind MD_BAND_CHORD_* */
/* The effect sequence: what the effects box plays by itself. An event is one hit of a kit sound.
 *   at      when, in eighths from the start: 0..127 over AMBIENT's sixteen bars (bar b, eighth e: 8 b + e);
 *           BAND's loop is eight bars: at % 64
 *   sound   0 none (the slot is free), 1 DROP, 2 PING, 3 BUBBLE, 4 CHIRP, 5 METAL, 6 ZAP, 7 WHISTLE, 8 GULL, 9 TWITTER,
 *           10 BLEEPS, 11 WHOOSH, 12 SURF, 13 THUNDER (the box's recipes, electronic_fx.h; for the three of noise the
 *           note is the colour)
 *   degree  0..14: a step of the home key's pentatonic, three octaves up from the C4 octave (md_band_fx_key),
 *           so a sequence stays in key whatever the chords are set to
 *   chance  how often it sounds, percent
 *   how     how it is played: ONCE, a hit on its step (in the pattern, sample-exact); or a gesture of several hits of
 *           the sound from its note through the scale: UP, DOWN, ARC (up and back), SPARKLE (at random). A gesture
 *           is not in the pattern: the module plays it from its main loop when the sequence comes to it (orrery.c:
 *           fx_gestures), so md_band_build leaves the event out
 * Two events on one eighth: the first in the list plays. An event on a step of AMBIENT's run takes the step. */
enum { MD_BAND_FX_ONCE, MD_BAND_FX_UP, MD_BAND_FX_DOWN, MD_BAND_FX_ARC, MD_BAND_FX_SPARKLE, MD_BAND_FX_HOWS };
/* The first event's how value can select the backing's generated triplet pulse. */
#define MD_BAND_FX_TRIPLETS MD_BAND_FX_HOWS
#define MD_BAND_FX_EVENTS 16u
#define MD_BAND_FX_DEGREES 15u
#define MD_BAND_FX_SPAN 128u
typedef struct { uint8_t at, sound, degree, chance, how; } md_band_fx_event_t;
/* BACKING: a backing to play over. Four chords (chord[0..3]) round, one or two bars each, the strings holding each
 * and keeping the tones two chords share (MD_PATTERN_COMMON_TONES: one pattern, the loop's length); a bass line of
 * sixteen sixteenths written in roles, not keys, so it follows whatever the chord is; the rhythm keys; the effect
 * sequence as BAND plays it; the lead left to the player.
 *   track 0 BASS    pattern k = the line on chord k (a link: its bars), launched link by link as BAND's
 *   track 2 CHORDS  every pattern the whole loop, a step a bar (not launched: it turns by itself)
 * A role: the chord's root (F1 .. E2), its third, fifth, seventh or the octave. What a chord has no such tone for is
 * named here, not guessed: the third of a SUS2 is its second, of a SUS4 its fourth, of a bare fifth the fifth; the
 * seventh of a minor chord, a suspended one or a fifth is the minor seventh, of a major triad or an ADD9 the sixth
 * (a triad says nothing of its seventh, and the sixth is in the key of both).
 * A step that is no tone of the chord (a passing note a player wrote) is kept as semitones over the root, 0 .. 23:
 * it moves with the root and is the same on every kind of chord (MD_BAND_ROLE_SEMI + the semitones).
 * MD_BAND_ROLE_DOWN puts either an octave lower: a line that falls under its root (C, B flat, G under C minor).
 * Each chord plays a line of its own (bass_role[k]: the module gives one of its four patterns to each), of eight
 * sixteenths (half a bar, twice), twelve eighth triplets (a bar of 12/8: the swing of a rhythm in three) or sixteen. */
enum { MD_BAND_SCENE_BAND, MD_BAND_SCENE_AMBIENT, MD_BAND_SCENE_BACKING, MD_BAND_SCENES };
#define MD_BAND_BACKING_CHORDS 4u
#define MD_BAND_BASS_STEPS 16u
enum { MD_BAND_ROLE_REST, MD_BAND_ROLE_ROOT, MD_BAND_ROLE_THIRD, MD_BAND_ROLE_FIFTH, MD_BAND_ROLE_SEVENTH, MD_BAND_ROLE_OCTAVE,
       MD_BAND_ROLES };
#define MD_BAND_ROLE_SEMI 8u                       /* 8 .. 31: that many semitones over the root, less 8 */
#define MD_BAND_ROLE_MASK 31u
#define MD_BAND_ROLE_DOWN 0x20u                    /* an octave lower */
#define MD_BAND_ROLE_TIE 0x40u                     /* held on from the step before (another key: slid to) */
#define MD_BAND_ROLE_ACCENT 0x80u
/* The layers a scene of any kind can play without (md_band_settings_t.off): a layer that is off keeps its place in
 * the bar and its patterns their lengths, with nothing in them, so it comes back in time. */
/* the rhythm machine's voices in five parts, each to be left out: the bass drum; the snares; the hi-hat and the
 * cymbals; the low percussion (conga, long bongo); the high (short bongo, claves, cowbell) */
enum { MD_BAND_DRUMS_BASS = 1u, MD_BAND_DRUMS_SNARE = 2u, MD_BAND_DRUMS_HATS = 4u, MD_BAND_DRUMS_LOW = 8u, MD_BAND_DRUMS_HIGH = 16u };
enum { MD_BAND_LAYER_STRINGS = 1u, MD_BAND_LAYER_BASS = 2u, MD_BAND_LAYER_DRUMS = 4u, MD_BAND_LAYER_AIR = 8u, MD_BAND_LAYER_ALL = 15u };
typedef struct {
    uint8_t bass_seq;                  /* ARP_SEQS index */
    uint8_t chord_octave;              /* 0..4: chord roots from C2 + 12 x octave */
    md_band_chord_t chord[MD_BAND_LINKS];
    uint16_t rhythm_keys;              /* Mini Pops keys down, bit k = key k (0..9) */
    uint8_t rhythm_section;            /* lever: 0 A, 1 B */
    uint8_t extras;                    /* bit 0 tambourine, 1 guiro, 2 quijada (the extra rhythms on) */
    uint8_t drums_off;                 /* the machine's voices left out of the rhythm keys' hits, MD_BAND_DRUMS_* bits */
    uint8_t scene;                     /* MD_BAND_SCENE_*: AMBIENT plays chord[0..7], two bars each
                                        * (sixteen bars as two eight-bar links), a NONE a rest; BACKING chord[0..3] */
    uint8_t amb_arp;                   /* AMBIENT effects track: 1 a background run up the chord each second bar */
    uint8_t phrase;                    /* AMBIENT: the lead plays a phrase of its own on the chords (track 1): 0 none,
                                        * 1 HARP (long notes that rise, answer, climb, settle), 2 LONG TONES (one or two
                                        * a chord, an octave lower: for a sound that swells), 3 BELLS (a few short high
                                        * notes off the beat, left to ring), 4 CALLS (three notes and six bars of quiet) */
    int8_t phrase_shift;               /* the phrase's keys, semitones (a sound that speaks octaves over its key: -12) */
    uint8_t song_on;                   /* the player's sequences play the lead track (in place of the phrase) */
    uint8_t seq_div[MD_BAND_SEQS];     /* each sequence's step: 0 a sixteenth, 1 an eighth, 2 a quarter */
    uint8_t seq[MD_BAND_SEQS][MD_BAND_SEQ_STEPS];
    md_band_fx_event_t fx[MD_BAND_FX_EVENTS];   /* the effect sequence (every scene) */
    uint8_t off;                       /* MD_BAND_LAYER_* bits: the layers that are silent (0: all play) */
    uint8_t bass_role[MD_BAND_BACKING_CHORDS][MD_BAND_BASS_STEPS];   /* BACKING: chord k's bass line, a role a step with
                                        * its TIE, ACCENT and DOWN bits */
    uint8_t bass_gate;                 /* BACKING: a bass note's length, percent of a step, 10..100 (else 50) */
    uint8_t bass_steps[MD_BAND_BACKING_CHORDS];   /* BACKING: chord k's line: 8 sixteenths (half a bar, twice a bar),
                                        * 12 eighth triplets (a bar) or 16 sixteenths (else 16) */
    uint8_t bass_swing;                /* BACKING: a line of sixteenths' swing, 50 (straight) .. 75 percent (else 50) */
    uint8_t chord_bars;                /* BACKING: bars a chord, 1 or 2 (else 2) */
} md_band_settings_t;

typedef struct {
    uint8_t links;                     /* 1..4 patterns in the chain */
    uint8_t bars[MD_PATTERNS_PER_TRACK];
    uint8_t total_bars;
} md_band_chain_t;

typedef struct {
    uint16_t drum_hits;                /* source hits placed (after the diode-matrix merge) */
    uint16_t drum_moved;               /* hits whose time had to move to the v1 grid */
    uint16_t drum_merged;              /* hits that landed on a step already holding that voice */
    uint16_t drum_error_permille;      /* largest move, in thousandths of a quarter note */
    uint8_t links_dropped;             /* chain links beyond four patterns, not played */
    uint8_t ties_as_slides;            /* ARP TIE steps to a new pitch, played as SLIDE */
} md_band_report_t;

/* Fill bank and chain from settings; the report states what the v1 grid could not keep. */
int md_band_build(const md_band_settings_t *, md_seq_bank_t *, md_band_chain_t *, md_band_report_t *);
/* The link (pattern) that bar `bar` (from the start) plays. */
uint32_t md_band_link_at(const md_band_chain_t *, uint32_t bar);
/* Main loop, while running: the link to queue now as a next-bar launch of BASS and CHORDS, or -1.
 * `bar` is the bar playing, `pattern` the bass pattern playing, `queued`/`requested` its pending
 * launch (all from the session snapshot). Queuing any time in the bar before a link change lands the
 * change exactly on the bar line; a whole bar of main-loop slack. A pending launch is never replaced. */
int md_band_next_link(const md_band_chain_t *, uint32_t bar, uint8_t pattern, uint8_t queued, uint8_t requested);
/* A sequence's length in bars for its step (0, 1, 2: one, two, four). */
uint32_t md_band_seq_bars(uint32_t div);
/* The song: the sequence (0..3) that bar `bar` from the start plays, round the slots that are set (a slot: 0 the
 * song's end, 1..4 A..D), each for its sequence's length; -1 when no slot is set. *slot, if given, is the slot and
 * *into the bars into it. */
int md_band_song_at(const uint8_t song[MD_BAND_SONG_SLOTS], const uint8_t div[MD_BAND_SEQS], uint32_t bar, uint32_t *slot, uint32_t *into);
/* Main loop, while running: the lead pattern to queue now as a next-bar launch, or -1 (as md_band_next_link). */
int md_band_song_next(const uint8_t song[MD_BAND_SONG_SLOTS], const uint8_t div[MD_BAND_SEQS], uint32_t bar, uint8_t pattern, uint8_t queued);
/* BACKING: the semitones over the chord's root that a role plays on a chord of that kind; -1 a rest (no such role,
 * or no chord). */
int md_band_role_interval(uint32_t kind, uint32_t role);
/* BACKING: the key the bass plays for that role on that chord (root 0..11), or -1. */
int md_band_bass_key(uint32_t root, uint32_t kind, uint32_t role);
/* BACKING: a step for a note `semitones` (0 .. 23) over the root of a chord of that kind: the chord's role where it
 * has a tone there (so the step follows the chords as their kind changes), else the semitones as they are. */
uint8_t md_band_role_of(uint32_t kind, uint32_t semitones);
/* BACKING: whether a step byte is one the builder knows (a record or a bank is checked with it). */
int md_band_role_valid(uint32_t step);
/* The key an effect event's degree plays: the pentatonic of the home chord (the first chord that is not NONE; major
 * on MAJ and MAJ7, else minor; C minor without one), from its root in the C4 octave. */
uint32_t md_band_fx_key(const md_band_settings_t *, uint32_t degree);
/* The velocity an event of that sound (1..13) plays at: the recipes differ in strength and the long ones sit further
 * back than the struck ones, the sequence evens them. */
uint32_t md_band_fx_velocity(uint32_t sound);
#endif
