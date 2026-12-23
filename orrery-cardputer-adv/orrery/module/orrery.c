/* SPDX-License-Identifier: GPL-3.0-only */
/* ORRERY: the seventies' synths of a Jarre record in one fm1-dock module, so they play together: the Eminent 310
 * strings as the bed, an ARP 2600 as the lead on the keys, a second 2600 as the bass with its 1601's sequences and
 * patterns, the Korg Mini Pops 7 as the drums, a tape echo with a send from the strings and the lead, a reverb, and a
 * chord a link of the bass pattern, so the strings move with the bass.
 *
 * Since M3-04 the module runs on the portable meloDock session (core/session.h): one clock, one sequencer and the
 * fixed mixer drive the instruments through their adapters. The 1601 sequences and the Mini Pops rhythms are
 * converted into patterns (module/band.c); the engines' own sequencers stay off. The echo and reverb are the
 * module's (effects/), and the dock's global room is asked to stay off. The panel is as before:
 *
 *   EDIT          STRINGS page:  KNOB1..4 attack, release, chorus, phaser; ALGORITHM the registration; FX the colour
 *   GLO           LEAD page:     ALGORITHM the sound (SOFT LEAD, LASER HARP, the 2600's ten, the Synthex's other 79); KNOB1..4 cutoff,
 *                                resonance, glide, level; SELECT the run: OFF, PENTA / SCALE / CHORD, FAST (70 ms) or
 *                                1/16: a key (or a MIDI note) plays a rise through the chord's scale, two octaves up
 *   ENV           BASS page:     ALGORITHM the patch, SELECT the sequence (eight, with their patterns); KNOB1..4
 *                                cutoff, (sweep: not in this version), tempo, level
 *   LFO           DRUMS page:    the white keys from F3 are the rhythm keys (one at a time: combining them is over the
 *                                audio budget), the black ones
 *                                F#3 G#3 A#3 the tambourine, guiro, quijada; OCT- / OCT+ the lever; ALGORITHM one
 *                                rhythm; KNOB1..4 tempo, level, balance, the extras' level
 *   SEQ           CHORDS page:   SELECT the link, KNOB1 its root, KNOB2 its kind (-, MIN, MAJ, MIN7, MAJ7, SUS2,
 *                                SUS4, 5TH), KNOB3 the strings' octave, KNOB4 the strings' level. REC: LATCH, the
 *                                keys set the chord instead of playing the lead (the link under the cursor)
 *   SEQ again     STEPS page:    the player's four sequences on the lead's sound, and SEQ once more the SONG page. On
 *                                a BACKING setup the STEPS page is its bass line instead (and there is no SONG): the
 *                                keys write a step and go on (a tone of the chord follows the chords; any other note
 *                                moves with the root), ARP a rest; SELECT the step; KNOB1..4 note, tie, accent, the
 *                                notes' length. Written while it plays, it is heard from the step's next turn
 *   FX            MIX page, FX again ECHO page: KNOB1..4 the four levels; ALGORITHM the reverb; on ECHO: ALGORITHM
 *                                the time (OFF, 1/16 .. 1/2 of the tempo), KNOB1..4 feedback, tone, the strings'
 *                                send, the lead's send; SELECT the hall (HALLS: ROOM .. ENDLESS)
 *   keys          play the page's part: the strings on STRINGS / CHORDS, the bass on BASS, else the lead
 *   SEL           solo the page's part (again: everyone); the header says SOLO
 *   FX held       KNOB1 sweeps the master low-pass cutoff, KNOB2 its resonance (FX alone still changes page)
 *   PRESETS       on every page: the setup (sixteen, round; module/setups.h is where they are written), its name
 *                 over the page for two seconds; each setup
 *                 is a scene: AMBIENT (the default: slow strings, soft bass, soft drums, the effects box, a lead with
 *                 a background run, droplets and rising chirps, long echo, big hall: six parts) or BAND;
 *                 SEL on PARTS rounds the background parts: none, the box's run, then each of the lead's phrases
 *                 (HARP, LONG TONES, BELLS, CALLS) without the run and with it
 *   FX            cycles MIX (four levels, reverb, scene), PARTS (the wind's level and colour, the effects box, the lead's echo
 *                 send; ALGORITHM its reverb; SELECT the gestures' speed; the keys play the box: see fx_key), FX SEQ
 *                 and ECHO
 *   FX SEQ        the effect sequence: the sixteen events the effects box plays by itself, on a line of the setup's
 *                 sixteen bars (BAND: eight). SELECT the event; KNOB1..4 when (bar.eighth), its sound (none, or one
 *                 of the box's thirteen, DROP .. THUNDER: setups.h says what each is), its note (a step of the
 *                 setup's pentatonic: always in key; the colour of a sound of noise), its chance; a key sets the
 *                 note; ARP how the event is played, round: ONCE, or a gesture of the sound from its note, UP the
 *                 scale, DOWN, ARC (up and back), SPARKLE (a taller mark on the line); ALGORITHM a whole pattern
 *                 (setups.h's FX_PATTERNS, EMPTY .. CASCADES, and YOURS: the one edited here, kept while the others
 *                 are tried); SEL
 *                 solos the box. Each edit is heard at once and is kept with the setup
 *   AMBIENT       opens on the LEAD page: the keys play a soft lead over the bed (strings, bass, soft drums,
 *                 and the effects box: the background run, droplets, chirps and the wind on one channel)
 *                 or BAND (the 1601 bass sequences, the Mini Pops, the chord links)
 *   PLAY          the scene: everything starts together on one clock, and stops
 *   ARP           all notes off; SAVE: the settings now (else two seconds after a change)
 *   SMK-37        pads (channel 10, notes 36..51): mutes, everyone back, the next setup, PLAY; the four sections, the
 *                 key down and up, a wind gust, a bell (see pad()); faders CC 70..73: strings, bass, drums, box
 *                 levels, or with FADER BANK lit the PLAY page's four knobs; < and > the section before and after;
 *                 KNOB BANK the PLAY page and back; the pitch wheel bends the lead; mod wheel CC 1: the master
 *                 low-pass; pedal CC 64: the lead's sustain; the outer keys go on from the panel's (the lead; on a
 *                 backing's BASS LINE page they write steps too)
 *   keys          the lead (OCT- / OCT+ its octave); MIDI notes the lead too, PC its sound (0 SOFT LEAD, 1 LASER HARP, 2..11 the 2600's, then the Synthex's), CC 74 its cutoff
 *
 * Contexts: render() is the audio interrupt and only calls md_session_render. Everything else is the main loop,
 * which talks to the session through its bounded command ring, staged edits and published snapshot. */
#include "hb_module.h"
#include "core/session.h"
#include "module/band.h"
#include "instruments/arp.h"
#include "instruments/eminent.h"
#include "instruments/minipops.h"
#include "instruments/electronic_fx.h"
#include "instruments/synthex.h"
#include "instruments/harmonic.h"
#include "instruments/ensemble.h"
#include "effects/effects.h"
#include "engines/arp_presets.h"
#include "engines/mp_engine.h"

#define SET_MAGIC 0x32305252u                   /* "RR02": ORRERY's record (the hall and the phrase's style in it) */
#define SETUPS_MAGIC 0x32425252u                /* "RRB2": the setups' bank (bank 1): all of them, with their sequences
                                                 * (its size is checked too: a bank of another count is the factory's) */
#define C_ACC HB_RGB(255, 150, 60)              /* orange, as the decade's panels */
#define C_CREAM HB_RGB(235, 205, 130)
#define C_BLUE HB_RGB(90, 120, 170)
#define C_WHITE 0xFFFFu
#define C_GREY HB_RGB(110, 110, 110)
#define C_DIM HB_RGB(50, 46, 40)
#define C_BLACK 0u
#define T_BASS MD_BAND_BASS
#define T_LEAD MD_BAND_LEAD
#define T_STRINGS MD_BAND_CHORDS
#define T_DRUMS MD_BAND_DRUMS
#define T_FX MD_BAND_FX

enum { PG_STRINGS, PG_LEAD, PG_BASS, PG_DRUMS, PG_CHORDS, PG_MIX, PG_ECHO, PG_PARTS, PG_FXSEQ, PG_STEPS, PG_SONG, PG_PLAY, N_PAGES };
enum { CH_NONE, CH_MIN, CH_MAJ, CH_MIN7, CH_MAJ7, CH_SUS2, CH_SUS4, CH_5TH, CH_MIN9, CH_ADD9, N_KINDS };
static const char *const PAGE_NAME[N_PAGES] = {"STRINGS", "LEAD", "BASS", "DRUMS", "CHORDS", "MIX", "ECHO", "PARTS", "FX SEQ", "STEPS", "SONG", "PLAY"};
static const char *const PART_NAME[5] = {"BASS", "LEAD", "STRINGS", "DRUMS", "FX BOX"};   /* by track */
static const char *const KIND_NAME[N_KINDS] = {"-", "MIN", "MAJ", "MIN7", "MAJ7", "SUS2", "SUS4", "5TH", "MIN9", "ADD9"};
static const uint8_t KIND_IV[N_KINDS][4] = {{0, 0, 0, 0}, {0, 3, 7, 12}, {0, 4, 7, 12}, {0, 3, 7, 10}, {0, 4, 7, 11}, {0, 2, 7, 12}, {0, 5, 7, 12}, {0, 7, 12, 19},
                                           {0, 3, 10, 14}, {0, 4, 7, 14}};
static const char *const NOTE_NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
#define N_RUNS 7u
#define RUN_MAX 24u
/* AMBIENT's lead phrases (band.c: lead_phrase), and the halls: the reverb's kind, size and damping as one choice */
static const char *const PHRASE_NAME[MD_BAND_PHRASES + 1u] = {"NONE", "HARP", "LONG TONES", "BELLS", "CALLS"};
#define N_HALLS 8u
#define HALL_BAND 2u
#define HALL_AMBIENT 3u
static const struct { const char *name; uint8_t kind, size, damping; } HALLS[N_HALLS] = {
    {"ROOM", MD_REVERB_ROOM, 60, 45}, {"PLATE", MD_REVERB_PLATE, 80, 30}, {"HALL", MD_REVERB_HALL, 70, 50},
    {"BIG HALL", MD_REVERB_HALL, 90, 35}, {"DARK HALL", MD_REVERB_HALL, 100, 65}, {"CATHEDRAL", MD_REVERB_CATHEDRAL, 45, 40},
    {"VAST", MD_REVERB_CATHEDRAL, 70, 45}, {"ENDLESS", MD_REVERB_CATHEDRAL, 100, 35}};
static const char *const RUN_NAME[N_RUNS] = {"OFF", "PENTA FAST", "PENTA 1/16", "SCALE FAST", "SCALE 1/16", "CHORD FAST", "CHORD 1/16"};
static const char *const EC_DIV_NAME[7] = {"OFF", "1/16", "1/8", "1/8.", "1/4", "1/4.", "1/2"};
static const char *const REG_NAME[EM_N_REG] = {"STRINGS", "CELLO", "VIOLIN", "FULL"};
/* the strings' voices (str_reg): the Eminent's four registrations, then Caravel's fourteen ENSEMBLE pads (its alternate) */
#define STR_VOICES (EM_N_REG + ENS_N_PRESETS)
#define STR_ENS (set.str_reg >= EM_N_REG)
#define STR_PAD ((set.str_reg - EM_N_REG) % ENS_N_PRESETS)
static const int8_t WHITE[27] = { 0, -1, 1, -1, 2, -1, 3, 4, -1, 5, -1, 6, 7, -1, 8, -1, 9,
                                  -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };

typedef struct { uint8_t root, kind; } chord_t;
#include "module/setups.h"                      /* the factory setups and effect patterns: where a style set is written */
static const char *const SECTION_NAME[N_SECTIONS] = {"INTRO", "MAIN", "LIFT", "OUTRO"};
typedef struct {                                /* the settings: the module's record (7S01's layout, then the sequence) */
    uint32_t magic;
    uint8_t page, oct, latch, cursor;
    uint8_t lead_patch, bass_patch, bass_seq;
    uint8_t str_reg, str_att, str_rel, str_ens, str_ph, str_col, str_oct;
    int8_t lead_cut, bass_cut;
    uint8_t lead_res, lead_glide, bass_sweep;   /* (255: the patch's / the sequence's own) */
    uint8_t phaser;                             /* FX + KNOB3 / KNOB4: the lead's phaser (the low four bits, 0 off .. 10)
                                                 * and the effects box's (the high four). The byte was padding, 0 in every
                                                 * record and bank 0.1.0 wrote (base_defaults clears them whole) */
    uint16_t tempo, rh_keys;
    uint8_t rh_section, rh_xmask, rh_extra, rh_balance;   /* rh_xmask: bits 0..2 the extras on, bits 3..7 the machine's
                                                 * parts off (MD_BAND_DRUMS_* << 3; 0 in every record before: all play) */
    uint8_t lvl[4];                             /* strings, lead, bass, drums: percent */
    uint8_t reverb, ec_div, ec_fb, ec_tone, ec_str, ec_lead;
    chord_t chord[ARP_CHAIN];
    uint8_t scene;                              /* MD_BAND_SCENE_AMBIENT (the default) or _BAND */
    uint8_t amb_arp;                            /* AMBIENT: the lead's background run on */
    uint8_t lvl_wind, lvl_fx, lead_rev;         /* PARTS page: the wind's level, the effects box's, the lead's reverb */
    uint8_t wind_col;                           /* PARTS page: the wind's colour, low to high */
    uint8_t lead_soft;                          /* the lead: 0 the 2600's lead_patch, 1 SOFT LEAD, 2 the Synthex's lead_sx,
                                                 * 3 the HARMONIC voice (lead_sx too), 4 SWELL LEAD */
    uint8_t setup;                              /* which of the setups this is */        
    uint8_t hall;                               /* ECHO + SELECT: the reverb's hall (HALLS) */
    uint8_t motion;                             /* MIX + SELECT: the slow filter sweeps' depth, percent */
    uint8_t lead_sx;                            /* the Synthex patch (0..79) when lead_soft is 2; the HARMONIC sound (0..7) when 3 */
    uint8_t run;                                /* LEAD + SELECT: a key plays a rising run (0 off; in the tail padding) */
    int8_t fx_speed;                            /* PARTS + SELECT: the gestures' speed, -4 slow .. +4 fast (0 as made) */
    uint8_t phrase;                             /* AMBIENT: the lead's own phrase, 0 none or its style (PARTS + SEL) */
    md_band_fx_event_t fx[MD_BAND_FX_EVENTS];   /* FX SEQ: the effect sequence, what the effects box plays by itself */
} set_t;
_Static_assert(sizeof(set_t) <= 240u, "the settings record");
_Static_assert(sizeof(set_t) == 152u, "a change of layout needs new magics: saved records and banks are read as they are");
_Static_assert(__builtin_offsetof(set_t, phaser) == 23u && __builtin_offsetof(set_t, tempo) == 24u, "phaser is the old padding byte");
_Static_assert(__builtin_offsetof(set_t, lead_patch) == 8u, "keep_hash leaves out the panel's four bytes");
#define PH_LEAD ((uint32_t)set.phaser & 15u)
#define PH_BOX ((uint32_t)set.phaser >> 4)
_Static_assert(4u + N_SETUPS * sizeof(set_t) <= 8176u, "the setups' bank");

static const hb_host_t *H;
static set_t set;
static uint32_t dirty, t_save, drawn = ~0u, drawn_page = ~0u, room_forced;

/* ---- the session and what it plays: caller-owned instances, all in the module's RAM */
static md_session_t S;
static md_arp_state_t bass_state, lead_state;
static md_eminent_state_t strings_state;
static md_minipops_state_t drums_state;
static md_instrument_t inst[MD_TRACKS];
static md_fx_echo_t echo_state;
static md_fx_reverb_t reverb_state;
static md_fx_filter_t master_state, warm_state;
static md_effect_t echo_fx, reverb_fx, master_fx, warm_fx;
static md_fx_phaser_t lead_ph_state, box_ph_state;   /* a phaser on the lead and one on the effects box (the records ran the
                                                 * organ and the VCS 3 through one): inserts, idle at 0 */
static md_effect_t lead_ph_fx, box_ph_fx;
static md_electronic_fx_state_t fx_state;       /* the effects box (track 4): run, droplets, chirps, the wind */
static md_synthex_state_t sx_state;             /* the Elka Synthex: the lead track's alternate (the laser harp) */
static md_instrument_t sx;
static md_harmonic_state_t hm_state;            /* the HARMONIC voice (two generators of sixteen harmonics): the lead's third */
static md_instrument_t hm;
static md_ensemble_state_t ens_state;           /* Caravel's ENSEMBLE: the strings track's alternate (its fourteen pads) */
static md_instrument_t ens;
static int32_t wind_sent = -1;                  /* the wind level the box last took */
static uint8_t wind_gust, gust_key;             /* a pad or PARTS's F# held: the wind at full (not saved) */
static uint8_t muted;                           /* the pads' mutes, a bit a track (not saved) */
/* the setups: complete snapshots (scene, chords, tempo, rhythm, sounds, levels, echo, the box), the one playing
 * is set; switching keeps each one's edits in RAM, SAVE writes them all to bank 1 */
static struct { uint32_t magic; set_t s[N_SETUPS]; } store;

/* ---- the player's own sequences and song (band.h): a setup's own, on the lead's sound. Four sequences of sixteen
 * steps written with the keys on the STEPS page (SEQ twice), and a song of up to sixteen slots on the SONG page (SEQ
 * three times), each slot one sequence played through. The setup now is kept with the settings record (the two are
 * 240 bytes, the record's most); SAVE keeps every setup's in bank 2. */
typedef struct {
    uint8_t step[MD_BAND_SEQS][MD_BAND_SEQ_STEPS];   /* a key (0 a rest), bit 7 tied to the step before */
    uint8_t song[MD_BAND_SONG_SLOTS];                /* 0 the end, 1..4 A..D */
    uint8_t div[MD_BAND_SEQS];                       /* a sequence's step: 0 1/16, 1 1/8, 2 1/4 */
    uint8_t on;                                      /* the song plays with the setup */
    int8_t macro[3];                                 /* the PLAY page's ENERGY, SPACE and BALANCE: how far from the setup's
                                                      * own, -50 .. +50 (they were the spare bytes: 0 in every record and
                                                      * bank written before, which is "as the setup is") */
} seq_t;
_Static_assert(sizeof(seq_t) == 88u && sizeof(set_t) + sizeof(seq_t) <= 240u, "the settings record with the sequences");
#define SEQS_MAGIC 0x32535252u                   /* "RRS2": as the setups' bank (the setups were renumbered) */
static seq_t sq;
static struct { uint32_t magic; seq_t s[N_SETUPS]; } sq_store;
_Static_assert(sizeof sq_store <= 8176u, "the sequences' bank");
static uint8_t sq_cur, sq_step, sq_slot, sq_last = 60;   /* STEPS: the sequence and the step; SONG: the slot; the last key written */
_Static_assert(__builtin_offsetof(seq_t, step) == 0u, "the bass line is the record's first sixteen bytes after the settings");
/* A BACKING keeps its arrangement in the same 88 bytes (it has no song of the lead's: its keys are the player's).
 * `on` says which the bytes are: ARR_MARK the arrangement; a backing's record or bank from before has 0 or 1 there
 * and gets the factory's (setups.h). Every byte not named is 0, and 0 always means "as the factory has it", so an
 * arrangement written by an earlier build reads as it was:
 *   step[0..3]   the bass's four patterns, A to D: a step as band.h has them (a role of the chord, or semitones over
 *                its root; DOWN an octave under). C and D were kept for a second voice and are 0 in every arrangement
 *                written before them
 *   song[0]      the bass's gate: its notes' length, percent of a step, 10..100
 *   song[1]      chord i's pattern, bits 2i .. 2i + 1: 0 A .. 3 D (0 in every arrangement before: all A)
 *   song[2]      bits 0..1 the bars a chord (0 the factory's, 1 or 2); bit 2 + i: pattern i is eight steps, not
 *                sixteen; bits 6, 7: pattern A, B is twelve eighth triplets (a bar of 12/8)
 *   song[3]      bit 7: the order plays; bits 0..4 the bass's swing over 50 percent (0 .. 25); bits 5, 6: pattern C,
 *                D is twelve
 *   song[4..11]  the four sections, two bytes each: bit 7 the player's own (else the factory's, setups.h), bits 0..3
 *                the layers that are out, bit 4 the bass plays pattern B (A and B change places), bit 5 the chords
 *                hold on the first, bit 6 the tambourine; then the energy
 *   song[12..15], div[0..3]   the order: up to eight entries, each bit 7 set, bits 0..1 the section, bits 2..5 how
 *                many times round the chords less one (a section that holds: how many chords); the first that is 0
 *                ends it */
#define ARR_MARK 2u
#define PAT(i) (sq.step[(i) & 3u])
#define PAT_LEN(i) pat_len(i)
#define LINE_GATE (sq.song[0])
#define CHORD_PATS (sq.song[1])
#define CHORD_PAT(c) (CHORD_PATS >> (2u * ((c) & 3u)) & 3u)
#define ARR_FLAGS (sq.song[2])
#define ARR_MORE (sq.song[3])
#define N_PATS 4u
#define SWING (50u + (ARR_MORE & 31u))
#define ARR_SEC(i) (&sq.song[4u + 2u * ((i) % N_SECTIONS)])
#define ORDER_SLOTS 8u
_Static_assert(MD_BAND_BASS_STEPS == MD_BAND_SEQ_STEPS, "the bass line is a sequence's sixteen bytes");
#define SONG_ON (!BACKING && sq.on == 1u && sq.song[0] >= 1u && sq.song[0] <= MD_BAND_SEQS)
static uint8_t *twelve_byte(uint32_t i, uint8_t *bit)   /* where pattern i's "twelve" is kept */
{
    i &= 3u;
    *bit = (uint8_t)(i < 2u ? 0x40u << i : 0x20u << (i - 2u));
    return i < 2u ? &ARR_FLAGS : &ARR_MORE;
}
static uint32_t pat_len(uint32_t i)              /* a bass pattern's steps: 8 or 16 sixteenths, or 12 eighth triplets */
{
    uint8_t bit, *t = twelve_byte(i, &bit);
    return ARR_FLAGS >> (2u + (i & 3u)) & 1u ? 8u : *t & bit ? 12u : 16u;
}
static void pat_len_set(uint32_t i, uint32_t n)
{
    uint8_t bit, *t = twelve_byte(i, &bit);
    ARR_FLAGS = (uint8_t)(n == 8u ? ARR_FLAGS | 4u << (i & 3u) : ARR_FLAGS & ~(4u << (i & 3u)));
    *t = (uint8_t)(n == 12u ? *t | bit : *t & ~bit);
}
static void seq_write(uint32_t key);
static char *put_key(char *p, uint32_t key);     /* a key's name: C4 is 60 */
static uint32_t seq_playing(uint32_t *slot_out);
static void seq_sanitize(seq_t *q, uint32_t setup)   /* the sequences of that setup, from flash: in range */
{
    const setup_t *f = &SETUPS[setup % N_SETUPS];
    uint32_t k;
    for (k = 0; k < 3u; k++) if (q->macro[k] < -50 || q->macro[k] > 50) q->macro[k] = 0;
    if (f->scene == MD_BAND_SCENE_BACKING) {     /* its arrangement; none yet, or not one: the factory's */
        if (q->on != ARR_MARK) {
            for (k = 0; k < (uint32_t)__builtin_offsetof(seq_t, macro); k++) ((uint8_t *)q)[k] = 0;
            for (k = 0; k < MD_BAND_BASS_STEPS; k++) q->step[0][k] = f->line[k];
            q->song[0] = f->gate;
            q->on = ARR_MARK;
            return;
        }
        for (uint32_t pattern = 0; pattern < MD_BAND_SEQS; pattern++)
            for (k = 0; k < MD_BAND_SEQ_STEPS; k++)
                if (!md_band_role_valid(q->step[pattern][k])) q->step[pattern][k] = 0;
        if (q->song[0] < 10u || q->song[0] > 100u) q->song[0] = f->gate;
        if ((q->song[2] & 3u) == 3u) q->song[2] &= (uint8_t)~3u;
        if ((q->song[3] & 31u) > 25u) q->song[3] &= 0xe0u;
        for (k = 0; k < N_SECTIONS; k++) {
            int8_t e = (int8_t)q->song[5u + 2u * k];
            if (e < -60 || e > 60) q->song[5u + 2u * k] = 0;
        }
        for (k = 0; k < ORDER_SLOTS; k++) {
            uint8_t *o = k < 4u ? &q->song[12u + k] : &q->div[k - 4u];
            *o = *o & 0x80u ? (uint8_t)(*o & 0xbfu) : 0u;
        }
        return;
    }
    for (k = 0; k < MD_BAND_SONG_SLOTS; k++) if (q->song[k] > MD_BAND_SEQS) q->song[k] = 0;
    for (k = 0; k < MD_BAND_SEQS; k++) if (q->div[k] > 2u) q->div[k] = 0;
    q->on = q->on == 1u;
}
static uint8_t restart;                         /* a setup changed while playing: start again once it is sent */
static uint8_t fx_cur;                          /* FX SEQ: the event under the cursor (not saved) */
static md_band_fx_event_t fx_own[MD_BAND_FX_EVENTS];   /* the player's own sequence while a pattern is tried (not saved) */
static uint8_t fx_own_kept;                     /* (of the setup that plays: another setup forgets it) */
static int32_t motion_bass = -1, motion_str = -1;   /* the sweeps' values last sent (-1: none) */
static int32_t swell_pm = 1000, swell_sent = -1;  /* the strings' swell: their level's share now (per mille), and the level last sent */
static uint32_t motion_t0;                      /* the main loop's ms when the band started */
#define SETUP_NAME (SETUPS[set.setup % N_SETUPS].name)
#define AMBIENT (set.scene == MD_BAND_SCENE_AMBIENT)
#define BACKING (set.scene == MD_BAND_SCENE_BACKING)
/* ---- the sections and what waits for the bar line (the PLAY page). A section is the setup played with some layers
 * out and the energy moved (setups.h: section_t); the one asked for, and a change of key, land on the next bar line:
 * the band's patterns are built again as they will be and given to the session for that line (arrange, send_bank).
 * Neither is saved: a setup starts in MAIN, in the key its chords are in. */
static uint8_t section = SEC_MAIN, section_next = 0xffu;   /* the one playing; the one asked for, 0xff none */
static int8_t key_next;                         /* semitones the chords move at the next bar line */
/* what was given to the session for the bar line and has not been reached yet: the screen goes on showing it as
 * waiting (the section it comes from, the semitones the key moved) until the bar `land_bar` begins */
static uint8_t section_from = 0xffu;
static int8_t key_from;
static uint32_t land_bar;
typedef struct { uint8_t off; int8_t energy; uint8_t extras, bass_b, own, hold; } sec_t;
static sec_t sec_of(uint32_t i)                 /* a section: the factory's, or the player's own of a backing */
{
    const section_t *f = &(SETUPS[set.setup % N_SETUPS].sections ? SETUPS[set.setup % N_SETUPS].sections : SECTIONS)[i % N_SECTIONS];
    sec_t s = {f->off, f->energy, f->extras, 0, 0, f->hold};
    if (BACKING && (ARR_SEC(i)[0] & 0x80u)) {
        uint8_t a = ARR_SEC(i)[0];
        s = (sec_t){(uint8_t)(a & 15u), (int8_t)ARR_SEC(i)[1], (uint8_t)(a & 0x40u ? X_TAMBOURINE : 0u), (uint8_t)(a >> 4 & 1u), 1,
                    (uint8_t)(a >> 5 & 1u)};
    }
    if (!BACKING) s.hold = 0;
    return s;
}
static void sec_put(uint32_t i, sec_t s)
{
    ARR_SEC(i)[0] = (uint8_t)(0x80u | (s.off & 15u) | (s.bass_b ? 0x10u : 0u) | (s.hold ? 0x20u : 0u) | (s.extras & X_TAMBOURINE ? 0x40u : 0u));
    ARR_SEC(i)[1] = (uint8_t)s.energy;
}
#define SEC (sec_of(section))
/* the pattern chord c's bass plays: the chord's own (CHORDS, KNOB4), A and B changed over in a section that plays B;
 * in a section that holds, every chord is the first */
static uint32_t pat_of(uint32_t c)
{
    sec_t e = SEC;
    uint32_t v = CHORD_PAT(e.hold ? 0u : c);
    return e.bass_b && v < 2u ? v ^ 1u : v;
}
static uint8_t *order_at(uint32_t k) { return k < 4u ? &sq.song[12u + k] : &sq.div[(k - 4u) & 3u]; }
#define ORDER_ON (BACKING && (ARR_MORE & 0x80u) && (*order_at(0) & 0x80u))
static uint8_t order_hold;                      /* a section asked for by hand: the order waits for the next PLAY */
static uint8_t line_rec;                        /* REC on a backing's STEPS page: the keys write where the bar is */
static uint32_t latch_keys;                     /* LATCH: the keys held now (a chord is read from them) */
static uint32_t kept[N_SETUPS];                 /* what SAVE last kept of each setup (keep_hash), or the banks gave */
static uint8_t unsaved_others;                  /* a setup that was left with changes SAVE has not kept */
static uint8_t sec_cur, ord_cur;                /* the SECTIONS page: the section and the order's entry under the cursors */
static uint32_t chord_bars(void)                /* a backing's bars a chord: the player's, else the factory's */
{
    return BACKING && (ARR_FLAGS & 3u) ? ARR_FLAGS & 3u : SETUPS[set.setup % N_SETUPS].chord_bars;
}
/* what OCT- brings back on a backing's STEPS and SECTIONS pages: the arrangement as it was before the last run of
 * changes (changes with under two seconds between them are one run). Again: forward. Not kept over a setup change. */
static seq_t undo_sq;
static uint8_t undo_has;
static uint32_t undo_t;
static void arr_edit(void);
static void arr_changed(void);
enum { M_INTENSITY, M_SPACE, M_BRIGHT };          /* seq_t.macro's three (MOVEMENT is set.motion) */

/* an SMK-37 (the host says which board it is): its own four buttons come as events (HB_F_XBTN), its outer keys, pads,
 * faders and wheels as MIDI. Not saved: */
static uint8_t smk;                             /* the host runs on one */
static uint8_t fader_bank;                      /* FADER BANK: 0 the faders are four levels, 1 the PLAY page's four knobs */
static uint8_t play_back = 0xffu;               /* KNOB BANK: the page PLAY was opened from */
static md_note_token_t outer_token[10];         /* the outer keys' notes on the bass (the bass line's page) */
static md_seq_bank_t first_bank;
static md_band_chain_t chain;
static md_band_report_t report;
static md_session_snapshot_t snap;              /* the last consistent snapshot */
static uint32_t running, cur_link = 0xffu;

/* What the session still has to be told: a group is resent until all of its commands fit the ring. */
enum { G_BANK_BAR = 1u << 13, G_FX = 1u << 12, G_SCENE = 1u << 10, G_BANK = 1u << 0, G_LEAD_SOUND = 1u << 1, G_LEAD = 1u << 2, G_BASS_SOUND = 1u << 3, G_BASS = 1u << 4,
       G_STRINGS = 1u << 5, G_DRUMS = 1u << 6, G_MIX = 1u << 7, G_ECHO = 1u << 8, G_TEMPO = 1u << 9 };
static uint32_t todo;

/* live notes: the token each key or MIDI note started, so its release finds it after octave changes */
static md_note_token_t key_token[27], midi_token[16][128], chord_token[4];
static uint8_t key_track[27];                   /* the part each held key started, for its key-up */
static uint8_t solo_track = 0xffu;              /* SEL: the part heard alone, 0xff none (not saved) */
static int32_t sweep_cut = 990, sweep_res;      /* FX held + KNOB1/2: the master filter (not saved) */
static uint32_t fx_held, fx_used;
static uint16_t rh_held;                         /* DRUMS: the rhythm keys down now */
static uint8_t n_chord_on;

static char *put_u(char *p, uint32_t v)
{
    if (v >= 100u) *p++ = (char)('0' + v / 100u % 10u);
    if (v >= 10u) *p++ = (char)('0' + v / 10u % 10u);
    *p++ = (char)('0' + v % 10u);
    *p = 0;
    return p;
}
static char *put_s(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *put_i(char *p, int32_t v) { if (v < 0) { *p++ = '-'; v = -v; } else if (v > 0) *p++ = '+'; return put_u(p, (uint32_t)v); }
static uint8_t clamp8(int32_t v, int32_t lo, int32_t hi) { return (uint8_t)(v < lo ? lo : v > hi ? hi : v); }
static int32_t q15(uint32_t pct) { return pct >= 100u ? 32767 : (int32_t)(pct * 32767u / 100u); }

/* ---- the parts as set: each a group of session commands */
static void touch(void) { dirty = 1; t_save = H->ms(); }
static int param(uint8_t track, uint16_t target, int32_t value) { return md_session_param(&S, track, target, value); }
static int command(uint8_t kind, uint8_t track, uint8_t arg, uint32_t value)
{
    md_command_t c = {.kind = kind, .track = track, .arg = arg, .value = value};
    return md_session_submit(&S, &c);
}
static void band_settings(md_band_settings_t *b)
{
    uint32_t k;
    b->bass_seq = set.bass_seq;
    b->chord_octave = set.str_oct;
    for (k = 0; k < MD_BAND_LINKS; k++) { b->chord[k].root = set.chord[k].root; b->chord[k].kind = set.chord[k].kind; }
    if (BACKING && SEC.hold)                    /* the chords wait on the first (its line too: pat_of) */
        for (k = 1; k < MD_BAND_BACKING_CHORDS; k++) b->chord[k] = b->chord[0];
    b->rhythm_keys = set.rh_keys;
    b->rhythm_section = set.rh_section;
    b->extras = (uint8_t)((set.rh_xmask & 7u) | SEC.extras);
    b->drums_off = (uint8_t)(set.rh_xmask >> 3);
    b->scene = set.scene;
    b->off = SEC.off;
    for (k = 0; k < MD_BAND_BACKING_CHORDS * MD_BAND_BASS_STEPS; k++)
        b->bass_role[k / MD_BAND_BASS_STEPS][k % MD_BAND_BASS_STEPS] = BACKING ? PAT(pat_of(k / MD_BAND_BASS_STEPS))[k % MD_BAND_BASS_STEPS] : 0u;
    for (k = 0; k < MD_BAND_BACKING_CHORDS; k++) b->bass_steps[k] = BACKING ? (uint8_t)PAT_LEN(pat_of(k)) : 16u;
    b->bass_gate = BACKING ? LINE_GATE : 50u;
    b->bass_swing = BACKING ? (uint8_t)SWING : 50u;
    b->chord_bars = (uint8_t)chord_bars();
    b->amb_arp = set.amb_arp;
    b->phrase = set.phrase;
    b->phrase_shift = set.lead_soft == 2u && set.lead_sx == 28u ? -12 : 0;   /* the Synthex's Chimes speak three octaves up */
    for (k = 0; k < MD_BAND_FX_EVENTS; k++) b->fx[k] = set.fx[k];
    b->song_on = SONG_ON;
    for (k = 0; k < MD_BAND_SEQS; k++) {
        uint32_t j;
        b->seq_div[k] = sq.div[k];
        for (j = 0; j < MD_BAND_SEQ_STEPS; j++) b->seq[k][j] = BACKING ? 0u : sq.step[k][j];   /* (a backing's are its line) */
    }
}
static int send_bank(uint32_t at_bar)          /* at_bar: for the next bar line (the session waits for it) */
{
    md_band_settings_t b;
    md_band_chain_t c;
    md_seq_bank_t *staging = md_session_edit_bank(&S);
    if (!staging) return 1;                     /* the last swap is not acknowledged yet */
    band_settings(&b);
    if (md_band_build(&b, staging, &c, &report)) return 1;
    if (at_bar ? md_session_publish_bank_at_bar(&S) : md_session_publish_bank(&S)) return 1;
    chain = c;
    return 0;
}
static int send_sound(uint8_t track, const uint8_t *settings)
{
    if (md_session_pending(&S) & 2u) return 1;  /* one sound in flight */
    return md_session_stage_sound(&S, track, MD_ARP_SETTINGS_VERSION, settings, MD_ARP_SETTINGS_BYTES) != MD_OK;
}
static int send_list(uint8_t track, const int32_t (*list)[2], uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) if (param(track, (uint16_t)list[i][0], list[i][1])) return 1;
    return 0;
}
/* The lead's sounds: SOFT LEAD (the 2600's ARP LEAD made soft), LASER HARP (the Synthex's own "Ring mod."), the
 * 2600's ten as they are, the Synthex's other 79 factory patches, then the HARMONIC voice's eight (at the end: the
 * places 0.1.0 gave the others stay). A Synthex sound binds the lead track to the Synthex (its alternate
 * instrument), a HARMONIC one to that voice (its third); the others bind it back to the 2600. */
#define SOFT_BASE 3u                             /* ARP LEAD under SOFT LEAD */
#define LEAD_SWELL_KIND 4u
#define LEAD_BASE (set.lead_soft == 1u || set.lead_soft == LEAD_SWELL_KIND ? SOFT_BASE : set.lead_patch % ARP_N_PATCHES)
#define SX_FIRST (2u + ARP_N_PATCHES)            /* the Synthex patches after the 2600's */
#define HM_FIRST (SX_FIRST + MD_SYNTHEX_PATCHES - 1u)   /* the HARMONIC sounds after those */
#define LEAD_SWELL (HM_FIRST + MD_HARMONIC_SOUNDS)
#define N_LEAD_SOUNDS (LEAD_SWELL + 1u)
#define SWELL_CUTOFF 34
static const uint8_t SWELL_SETTINGS[MD_ARP_SETTINGS_BYTES] = {
    /* Two saws, oscillator 2 two cents sharp. Noise, ring, sync and sub are off. */
    ARP_SAW, 2, 50, 82, ARP_SAW, 2, 52, 70, 0, 0, 0, 0,
    SWELL_CUTOFF, 16, 36, 46, 0, 0, 23, 0,   /* filter, modulation, drive, glide */
    49, 61, 70, 72, 47, 64, 92, 61,         /* filter ADSR, amp ADSR */
    ARP_LFO_TRI, 70, 1, 0, 55, 0, 0, 0       /* LFO, volume, reserved, accent, envelope pitch */
};
static const uint8_t *lead_settings(void)
{
    return set.lead_soft == LEAD_SWELL_KIND ? SWELL_SETTINGS : MD_ARP2600.presets[LEAD_BASE].settings;
}
/* the Synthex's own level: its patches are loud, and not equally: the struck and the soft ones (a held G4 measured,
 * tools scratch sx.c) come up to where the brass and the laser harp sit at 40. The engine taken at dock b3180ee
 * decodes the factory panel records as corrected against the recordings; the laser harp and the three that moved
 * more than 3 dB by it are put back where they were (the same G4, both engines) */
static int32_t sx_level(uint32_t patch)
{
    switch (patch) {
    case 23: return 67;                          /* Clavichord I: it falls away now */
    case 27: return 21;                          /* Electric piano II */
    case 28: return 55;                          /* Chimes */
    case 29: return 85;                          /* Vibes */
    case 36: return 51;                          /* Ring mod., the laser harp */
    case 39: return 58;                          /* Whistle */
    case 60: case 73: case 74: case 44: return 80;   /* Plink, Marimba, Harp, Echo: plucked, they fall away */
    default: return 40;
    }
}
static uint32_t sx_ring;                         /* "Ring mod.": the laser harp */
/* the HARMONIC sounds' levels: a held key of the four that sustain where SOFT LEAD's is at the same fader (70.5 dB,
 * measured through the module: the organ too); the struck ones as they are, their first half second about the laser
 * harp's */
static const uint8_t HM_LEVEL[MD_HARMONIC_SOUNDS] = {100, 90, 100, 57, 87, 60, 90, 113, 50};
static uint32_t lead_pos(void)
{
    if (set.lead_soft == 1u) return 0;
    if (set.lead_soft == LEAD_SWELL_KIND) return LEAD_SWELL;
    if (set.lead_soft == 3u) return HM_FIRST + set.lead_sx % MD_HARMONIC_SOUNDS;
    if (set.lead_soft == 2u)
        return set.lead_sx == sx_ring ? 1u : SX_FIRST + (set.lead_sx < sx_ring ? set.lead_sx : set.lead_sx - 1u);
    return 2u + set.lead_patch % ARP_N_PATCHES;
}
static void lead_set(uint32_t p)                /* 0 SOFT LEAD, 1 LASER HARP, 2..11 the 2600's, 12..90 the Synthex's, 91..98 HARMONIC */
{
    if (p >= N_LEAD_SOUNDS) p = N_LEAD_SOUNDS - 1u;
    if (p == 0) { set.lead_soft = 1; set.lead_res = 15; set.lead_glide = 20; set.lead_cut = 5; }
    else if (p == 1) { set.lead_soft = 2; set.lead_sx = (uint8_t)sx_ring; }
    else if (p < SX_FIRST) { set.lead_soft = 0; set.lead_patch = (uint8_t)(p - 2u); set.lead_res = set.lead_glide = 255; }
    else if (p < HM_FIRST) { set.lead_soft = 2; p -= SX_FIRST; set.lead_sx = (uint8_t)(p < sx_ring ? p : p + 1u); }
    else if (p == LEAD_SWELL) { set.lead_soft = LEAD_SWELL_KIND; set.lead_res = 16; set.lead_glide = 0; set.lead_cut = 0; }
    else { set.lead_soft = 3; set.lead_sx = (uint8_t)(p - HM_FIRST); }
}
static void lead_select(int32_t pos)
{
    lead_set((uint32_t)(pos < 0 ? 0 : pos));
    todo |= G_SCENE | G_LEAD_SOUND;              /* the binding first */
}
static void lead_name(char *out)                 /* the sound's name, upper case (the Synthex's are mixed) */
{
    const char *n = set.lead_soft == LEAD_SWELL_KIND ? "SWELL LEAD" : set.lead_soft == 1u ? "SOFT LEAD" :
                    set.lead_soft == 0u ? ARP_PATCHES[set.lead_patch % ARP_N_PATCHES].name :
                    set.lead_soft == 3u ? md_harmonic_name(set.lead_sx) :
                    set.lead_sx == sx_ring ? "LASER HARP" : md_synthex_name(set.lead_sx);
    uint32_t i;
    for (i = 0; n[i] && i < 15u; i++) out[i] = (char)(n[i] >= 'a' && n[i] <= 'z' ? n[i] - 32 : n[i]);
    out[i] = 0;
}
/* The lead's vibrato: quick and shallow, 5.4 times a second and 12 cents each way (the engine's smallest depth).
 * SOFT LEAD's was 24 cents each way every two and a half seconds, and ARP LEAD's own (the one 2600 patch with a
 * vibrato in its book) 36 cents once a second: measured on a held key, and heard as a lead out of tune ("gnällig",
 * the owner, 2026-12-11). A 2600 patch that has a vibrato gets this one; one that has none stays without. */
#define VIB_RATE 70
#define VIB_DEPTH 1
static int send_lead(void)
{
    /* AMBIENT: the soft lead you play over the bed: two triangle oscillators a few cents apart, a gentle swell
     * and long release, a vibrato (above), a little glide (set below), a mellow filter */
    static const int32_t SOFT[][2] = {
        {MD_ARP_OSC1_WAVE, 2}, {MD_ARP_OSC1_LEVEL, 90}, {MD_ARP_OSC2_WAVE, 2}, {MD_ARP_OSC2_LEVEL, 60},
        {MD_ARP_OSC2_DETUNE, 56}, {MD_ARP_NOISE_LEVEL, 0}, {MD_ARP_SUB_LEVEL, 0}, {MD_ARP_RING_LEVEL, 0},
        {MD_ARP_LFO_WAVE, 0}, {MD_ARP_LFO_RATE, VIB_RATE}, {MD_ARP_LFO_PITCH, VIB_DEPTH}, {MD_ARP_LFO_FILTER, 0},
        {MD_ARP_SAMPLE_HOLD_FILTER, 0}, {MD_ARP_AMP_ATTACK, 55}, {MD_ARP_AMP_DECAY, 60}, {MD_ARP_AMP_SUSTAIN, 85},
        {MD_ARP_AMP_RELEASE, 75}, {MD_ARP_FILTER_ENV, 10}, {MD_ARP_DRIVE, 0}, {MD_ARP_KEYBOARD_TRACK, 60}};
    /* the 2600's sustained patches are 4 to 9 dB over SOFT LEAD at the same fader (ARP LEAD the loudest: it clipped
     * the band by itself): each patch's level puts a held note where SOFT LEAD's is, so the LEAD fader means the
     * same whatever the sound (measured with tools/render_setups.c, a key held four seconds; the plucks as they are) */
    static const uint8_t LEAD_TRIM[ARP_N_PATCHES] = {62, 100, 100, 41, 68, 72, 100, 100, 100, 69};
    const arp_patch_t *q = &ARP_PATCHES[LEAD_BASE];
    if (set.lead_soft == 2u)                     /* the Synthex: its patch and level (the 2600's knobs rest) */
        return param(T_LEAD, MD_SYNTHEX_PATCH, set.lead_sx) || param(T_LEAD, MD_SYNTHEX_LEVEL, sx_level(set.lead_sx));
    if (set.lead_soft == 3u)                     /* the HARMONIC voice: the same */
        return param(T_LEAD, MD_HARMONIC_SOUND, set.lead_sx) || param(T_LEAD, MD_HARMONIC_LEVEL, HM_LEVEL[set.lead_sx % MD_HARMONIC_SOUNDS]);
    if (set.lead_soft == LEAD_SWELL_KIND)
        return param(T_LEAD, MD_ARP_CUTOFF, clamp8(SWELL_CUTOFF + set.lead_cut, 0, 100)) ||
               param(T_LEAD, MD_ARP_RESONANCE, set.lead_res) || param(T_LEAD, MD_ARP_GLIDE, set.lead_glide);
    if (set.lead_soft == 1u && send_list(T_LEAD, SOFT, sizeof SOFT / sizeof SOFT[0])) return 1;
    if (set.lead_soft == 0u && q->lfo_pitch && (param(T_LEAD, MD_ARP_LFO_RATE, VIB_RATE) || param(T_LEAD, MD_ARP_LFO_PITCH, VIB_DEPTH)))
        return 1;
    return param(T_LEAD, MD_ARP_CUTOFF, clamp8((int32_t)q->cutoff + set.lead_cut, 0, 100)) ||
           param(T_LEAD, MD_ARP_RESONANCE, set.lead_res == 255u ? q->reso : set.lead_res) ||
           param(T_LEAD, MD_ARP_GLIDE, set.lead_glide == 255u ? q->glide : set.lead_glide) ||
           param(T_LEAD, MD_ARP_LEVEL, set.lead_soft == 1u ? 100 : LEAD_TRIM[LEAD_BASE]);
}
/* ---- the macros (the PLAY page, and an SMK-37's faders): each moves several things from where the setup has them,
 * and nothing is written into the setup itself: the levels, sends and cutoffs below are what is sent, the setup's own
 * stay as they are.
 *   INTENSITY   the drums' level, half as far the bass's, the strings' a quarter as far the other way (a section
 *               adds its energy to the drums and the bass)
 *   MOVEMENT    the setup's own motion (set.motion): the slow sweeps' depth
 *   BRIGHTNESS  the bass's cutoff and the strings' filter (a section's energy opens the bass too); no resonance
 *   SPACE       the reverb sends of the strings and the lead, half as far their echo sends, a quarter the echo's
 *               feedback (never past 75 by this)
 * (macro[2] was BALANCE until the Studio's four: a value saved as that is read as BRIGHTNESS.) */
static int32_t energy(void)                     /* for the levels */
{
    int32_t e = (int32_t)sq.macro[M_INTENSITY] + SEC.energy;
    return e < -60 ? -60 : e > 60 ? 60 : e;
}
static int32_t bright(void)                     /* for the bass's cutoff */
{
    int32_t e = (int32_t)sq.macro[M_BRIGHT] + SEC.energy;
    return e < -60 ? -60 : e > 60 ? 60 : e;
}
static uint8_t backing_level(uint32_t v) { return clamp8((int32_t)v, 0, 100); }
static uint8_t level(uint32_t k)                /* set.lvl's order: strings, lead, bass, drums */
{
    int32_t v = set.lvl[k];
    if (k == 0u) v = v * (400 - sq.macro[M_INTENSITY]) / 400;
    if (k == 3u) v = v * (100 + energy()) / 100;
    if (k == 2u) v = v * (200 + energy()) / 200;
    return clamp8(v, 0, 100);
}
static uint8_t spaced(uint32_t v, int32_t part) { return clamp8((int32_t)v + sq.macro[M_SPACE] / part, 0, 100); }
static int send_bass(void)
{
    motion_bass = -1;
    const arp_patch_t *q = &ARP_PATCHES[set.bass_patch % ARP_N_PATCHES];
    /* AMBIENT's bass: the preset softened: low cutoff, a little glide, a gentle attack and long release */
    static const int32_t SOFT[][2] = {{MD_ARP_RESONANCE, 20}, {MD_ARP_FILTER_ENV, 20}, {MD_ARP_AMP_ATTACK, 35},
        {MD_ARP_AMP_SUSTAIN, 90}, {MD_ARP_AMP_RELEASE, 60}, {MD_ARP_GLIDE, 15}, {MD_ARP_LEVEL, 100}};
    if (AMBIENT && (send_list(T_BASS, SOFT, sizeof SOFT / sizeof SOFT[0]) ||
                    param(T_BASS, MD_ARP_CUTOFF, clamp8(34 + set.bass_cut, 0, 100)))) return 1;
    if (AMBIENT) return 0;
    return param(T_BASS, MD_ARP_CUTOFF, clamp8((int32_t)q->cutoff + set.bass_cut + bright() * 3 / 10, 0, 100)) ||
           param(T_BASS, MD_ARP_LEVEL, 100);
}
/* the effects box's base sound (the run): a glassy ping with a little drop into each note; droplets and chirps lock
 * their own recipe on their steps */
static const int32_t BOX[][2] = {{MD_FX_RECIPE, MD_FX_PING}, {MD_FX_DECAY_MS, 800}, {MD_FX_SWEEP_SEMITONES, 7},
    {MD_FX_SWEEP_MS, 40}, {MD_FX_TONE, 48}, {MD_FX_RESONANCE, 60}, {MD_FX_MOD_DEPTH, 0}, {MD_FX_LEVEL, 95},
    {MD_FX_SPREAD, 70}};                         /* (each sound a place of its own, the long ones travelling) */
static int fx_triplets(void)
{
    return BACKING && set.fx[0].how == MD_BAND_FX_TRIPLETS;
}
static int send_box(void)
{
    static const int32_t PULSE[][2] = {{MD_FX_RECIPE, MD_FX_ZAP}, {MD_FX_DECAY_MS, 120},
        {MD_FX_SWEEP_SEMITONES, 0}, {MD_FX_SWEEP_MS, 40}, {MD_FX_TONE, 26}, {MD_FX_RESONANCE, 60},
        {MD_FX_MOD_DEPTH, 1}, {MD_FX_LEVEL, 95}, {MD_FX_SPREAD, 28}};
    if (fx_triplets()) return send_list(T_FX, PULSE, sizeof PULSE / sizeof PULSE[0]);
    return send_list(T_FX, BOX, sizeof BOX / sizeof BOX[0]);
}
static int send_fx(void)                         /* the effects box's base sound and the wind's colour */
{
    wind_sent = -1;
    return send_box() || param(T_FX, MD_FX_WIND_COLOUR, set.wind_col);
}
static uint8_t pct(uint32_t v127) { return (uint8_t)((v127 * 100u + 63u) / 127u); }
static int32_t of_pct(uint32_t v) { return (int32_t)((v * 127u + 50u) / 100u); }
static void str_voice(uint32_t r)                /* a voice from the list; an ENSEMBLE pad brings its own knobs */
{
    set.str_reg = (uint8_t)(r % STR_VOICES);
    if (STR_ENS) {
        const ens_preset_t *q = &ENS_PRESETS[STR_PAD];
        set.str_att = pct(q->env[ENS_ATK]); set.str_rel = pct(q->env[ENS_REL]);
        set.str_ens = pct(q->e[ENS_DEPTH]); set.str_ph = pct(q->e[ENS_TONE]);
    }
}
static int send_strings(void)
{
    /* the pads differ by 9.5 dB as Caravel made them (ensemble_test prints each: STRING MACHINE the loudest, the two
     * choirs the quietest): each pad's level brings a held chord to the same RMS, so the STRINGS fader means the same
     * whatever the voice (percent, 200 twice) */
    static const uint8_t PAD_TRIM[ENS_N_PRESETS] = {83, 200, 114, 78, 78, 67, 194, 79, 136, 166, 100, 96, 77, 119};
    if (STR_ENS)                                 /* the pad, then the knobs over it: attack, release, ensemble, tone */
        return param(T_STRINGS, MD_ENSEMBLE_PRESET, (int32_t)STR_PAD) || param(T_STRINGS, MD_ENSEMBLE_ATTACK, of_pct(set.str_att)) ||
               param(T_STRINGS, MD_ENSEMBLE_RELEASE, of_pct(set.str_rel)) || param(T_STRINGS, MD_ENSEMBLE_ENS, of_pct(set.str_ens)) ||
               param(T_STRINGS, MD_ENSEMBLE_TONE, of_pct(set.str_ph)) || param(T_STRINGS, MD_ENSEMBLE_LEVEL, PAD_TRIM[STR_PAD]);
    return param(T_STRINGS, MD_EMINENT_REGISTRATION, set.str_reg) || param(T_STRINGS, MD_EMINENT_ATTACK, set.str_att) ||
           param(T_STRINGS, MD_EMINENT_RELEASE, set.str_rel) || param(T_STRINGS, MD_EMINENT_ENSEMBLE, set.str_ens) ||
           param(T_STRINGS, MD_EMINENT_PHASER, set.str_ph) || param(T_STRINGS, MD_EMINENT_COLOR, set.str_col != 0) ||
           param(T_STRINGS, MD_EMINENT_LEVEL, 100);  /* (65 while the phaser's feedback only made it louder: em_engine.c) */
}
static int send_drums(void)
{
    /* (its level is the mix's; with that at nothing the machine strikes nothing: no work for no sound) */
    return param(T_DRUMS, MD_MINIPOPS_LEVEL, set.lvl[3] ? 100 : 0) || param(T_DRUMS, MD_MINIPOPS_BALANCE, set.rh_balance) ||
           param(T_DRUMS, MD_MINIPOPS_QUIJADA, set.rh_extra) || param(T_DRUMS, MD_MINIPOPS_GUIRO, set.rh_extra) ||
           param(T_DRUMS, MD_MINIPOPS_TAMBOURINE, set.rh_extra);
}
static int send_mix(void)
{
    static const uint8_t TRACK_OF[4] = {T_STRINGS, T_LEAD, T_BASS, T_DRUMS};   /* set.lvl's order */
    int pulse = fx_triplets() && !(SEC.off & MD_BAND_LAYER_BASS);
    uint32_t k;
    /* AMBIENT: the reverb send per part: strings at the MIX page's amount, the lead at the PARTS page's,
     * the bass and drums light, the effects box deep */
    static const uint8_t AMBIENT_REVERB[4] = {0, 0, 30, 40};   /* strings, lead (set), bass, drums */
    static const uint8_t BACKING_REVERB[4] = {0, 0, 10, 25};   /* (a bass that moves: nearly dry) */
    for (k = 0; k < 4u; k++) {
        uint32_t rev = k == 1 ? spaced(set.lead_rev, 1) : k == 0 ? spaced(set.reverb, 1) : AMBIENT ? AMBIENT_REVERB[k] :
                       BACKING ? BACKING_REVERB[k] : set.reverb;
        int32_t lvl = k == 0 ? q15(level(0)) * swell_pm / 1000 : q15(level(k));   /* (the strings: under their swell) */
        if (param(TRACK_OF[k], MD_TARGET_MIXER | MD_MIX_LEVEL, lvl)) return 1;
        if (k == 0) swell_sent = lvl;
        if (param(TRACK_OF[k], MD_TARGET_MIXER | MD_MIX_REVERB_SEND, q15(rev))) return 1;
    }
    return param(T_DRUMS, MD_MINIPOPS_LEVEL, set.lvl[3] ? 100 : 0) ||
           param(T_FX, MD_TARGET_MIXER | MD_MIX_LEVEL, q15(backing_level(set.lvl_fx))) ||
           param(T_FX, MD_TARGET_MIXER | MD_MIX_PAN, pulse ? q15(55) : 0) ||
           param(T_FX, MD_TARGET_MIXER | MD_MIX_REVERB_SEND, q15(pulse ? 28u : 65u));
}
static int send_echo(void)
{
    uint32_t on = set.ec_div && set.ec_div < 7u;
    int32_t fb = set.ec_fb + sq.macro[M_SPACE] / 4;
    if (fb > 75 && fb > (int32_t)set.ec_fb) fb = set.ec_fb > 75u ? (int32_t)set.ec_fb : 75;   /* SPACE never past 75 */
    return param(T_STRINGS, MD_TARGET_MIXER | MD_MIX_ECHO_SEND, on && set.ec_str ? q15(spaced(set.ec_str, 2)) : 0) ||
           param(T_LEAD, MD_TARGET_MIXER | MD_MIX_ECHO_SEND, on && set.ec_lead ? q15(spaced(set.ec_lead, 2)) : 0) ||
           param(T_FX, MD_TARGET_MIXER | MD_MIX_ECHO_SEND, on ? q15(fx_triplets() ? 12u : 78u) : 0) ||
           (on && param(T_STRINGS, MD_TARGET_ECHO | MD_ECHO_SYNC, set.ec_div)) ||
           param(T_STRINGS, MD_TARGET_ECHO | MD_ECHO_FEEDBACK, clamp8(fb, 0, 100)) ||
           param(T_STRINGS, MD_TARGET_ECHO | MD_ECHO_TONE, set.ec_tone);
}
static int send_scene(void)
{
    /* the strings' warming filter, the reverb's character */
    return command(MD_CMD_BIND, T_LEAD, 0, set.lead_soft == 2u ? 1u : set.lead_soft == 3u ? 2u : 0u) ||   /* the Synthex, HARMONIC or the 2600 */
           command(MD_CMD_BIND, T_STRINGS, 0, STR_ENS ? 1u : 0u) ||           /* an ENSEMBLE pad or the Eminent */
           command(MD_CMD_BYPASS, T_STRINGS, 0, AMBIENT || set.motion || sq.macro[M_BRIGHT] ? 0u : 1u) ||
           command(MD_CMD_BYPASS, T_LEAD, 0, PH_LEAD ? 0u : 1u) || command(MD_CMD_BYPASS, T_FX, 0, PH_BOX ? 0u : 1u) ||
           (PH_LEAD && param(T_LEAD, MD_TARGET_INSERT_1 | MD_PHASER_MIX, (int32_t)PH_LEAD * 10)) ||
           (PH_BOX && param(T_FX, MD_TARGET_INSERT_1 | MD_PHASER_MIX, (int32_t)PH_BOX * 10)) ||
           param(T_STRINGS, MD_TARGET_REVERB | MD_REVERB_ALGORITHM, HALLS[set.hall % N_HALLS].kind) ||
           param(T_STRINGS, MD_TARGET_REVERB | MD_REVERB_SIZE, HALLS[set.hall % N_HALLS].size) ||
           param(T_STRINGS, MD_TARGET_REVERB | MD_REVERB_DAMPING, HALLS[set.hall % N_HALLS].damping);
}
static void pump(void)                          /* main loop: send what changed, in order */
{
    if ((todo & G_SCENE) && !send_scene()) todo &= ~G_SCENE;
    if (todo & G_SCENE) return;                  /* the binding first: later parameters are for its instrument */
    if ((todo & G_TEMPO) && !command(MD_CMD_TEMPO, 0, 0, (uint32_t)set.tempo * 256u)) todo &= ~G_TEMPO;
    if ((todo & G_BANK) && !send_bank(0)) todo &= ~(G_BANK | G_BANK_BAR);   /* (an edit by hand: at once, with what waited) */
    if ((todo & G_BANK_BAR) && !(todo & G_BANK) && !send_bank(1)) todo &= ~G_BANK_BAR;
    if ((todo & G_LEAD_SOUND) && (set.lead_soft == 2u || set.lead_soft == 3u || !send_sound(T_LEAD, lead_settings())))
        todo = (todo & ~G_LEAD_SOUND) | G_LEAD;     /* (the Synthex and HARMONIC take their sound as a parameter) */
    if ((todo & G_BASS_SOUND) && !(todo & G_LEAD_SOUND) &&
        !send_sound(T_BASS, MD_ARP2600.presets[set.bass_patch % ARP_N_PATCHES].settings))
        todo = (todo & ~G_BASS_SOUND) | G_BASS;
    /* the groups of parameters: while the band plays, one a pass. Each is five to a dozen events that the audio
     * takes at the head of one block; a section's change with a knob or two turned at the same moment put three or
     * four groups in the same block (fm1-emu: its worst block 3.7 points over the scene's own) */
#define GROUP(bit, ready, send) if ((todo & (bit)) && (ready)) { if (!(send)) todo &= ~(uint32_t)(bit); if (running) return; }
    GROUP(G_LEAD, !(todo & G_LEAD_SOUND), send_lead())
    GROUP(G_BASS, !(todo & G_BASS_SOUND), send_bass())
    GROUP(G_STRINGS, 1, send_strings())
    GROUP(G_DRUMS, 1, send_drums())
    GROUP(G_FX, 1, send_fx())
    GROUP(G_MIX, 1, send_mix())
    GROUP(G_ECHO, 1, send_echo())
#undef GROUP
}
static void band(uint32_t on);
static uint32_t playing_chord(void);
/* a scene's starting point; the knobs edit from there */
static void scene_defaults(void)
{
    set.str_reg = EM_STRINGS; set.str_ens = 100; set.str_col = 1; set.str_oct = 1;
    set.lead_patch = 3; set.lead_cut = 0; set.lead_res = set.lead_glide = 255; set.bass_patch = 7; set.bass_cut = 0;
    set.rh_keys = 0; set.rh_balance = 50; set.rh_extra = 70; set.ec_div = 3;
    set.hall = AMBIENT ? HALL_AMBIENT : HALL_BAND;
    if (AMBIENT) {
        /* Oxygène-like: 75 BPM, slow strings, a soft bass (or the wind), gliding lead with its background run,
         * droplets and rising chirps, a long echo and a big hall */
        set.tempo = 75; set.str_att = 85; set.str_rel = 90; set.str_ph = 8;
        set.lead_soft = 1; set.lead_glide = 20; set.lead_res = 15; set.lead_cut = 5; set.bass_patch = 0; set.amb_arp = 1;
        set.page = PG_LEAD;                      /* the keys play the soft lead over the bed */
        set.rh_keys = 1u << 5; set.rh_section = 0; set.rh_balance = 30;   /* Bossa Nova, soft and dark */
        /* the bed under the player: strings, bass, soft drums, wind, droplets and the run; the lead in front, wet */
        set.lvl[0] = 45; set.lvl[1] = 100; set.lvl[2] = 40; set.lvl[3] = 30;
        set.lvl_wind = 50; set.wind_col = 45; set.lvl_fx = 60; set.lead_rev = 50;
        set.reverb = 60; set.ec_fb = 62; set.ec_tone = 32; set.ec_str = 22; set.ec_lead = 45;
    } else {
        set.tempo = ARP_SEQS[set.bass_seq % ARP_N_SEQS].tempo; set.str_att = 75; set.str_rel = 80; set.str_ph = 15;
        set.lvl[0] = 60; set.lvl[1] = 100; set.lvl[2] = 55; set.lvl[3] = 50;
        set.reverb = 50; set.ec_fb = 45; set.ec_tone = 40; set.ec_str = 30; set.ec_lead = 35;
        set.lvl_wind = 0; set.wind_col = 45; set.lvl_fx = 0; set.lead_rev = set.reverb; set.lead_soft = 0;
    }
}
/* the settings a fresh record starts from, before a scene's defaults */
static void base_defaults(void)
{
    uint32_t k;
    for (k = 0; k < sizeof set; k++) ((uint8_t *)&set)[k] = 0;
    set.magic = SET_MAGIC;
    set.oct = 3; set.page = PG_STRINGS;          /* the keys from F4 (OCT- three times: F1) */
    set.lead_patch = 3; set.bass_patch = 7; set.bass_seq = 1;
    set.str_reg = EM_STRINGS; set.str_att = 75; set.str_rel = 80; set.str_ens = 100; set.str_ph = 15; set.str_col = 1; set.str_oct = 1;
    set.lead_res = set.lead_glide = set.bass_sweep = 255;
    set.rh_balance = 50; set.rh_extra = 70;
    set.reverb = 50; set.ec_div = 3; set.ec_fb = 45; set.ec_tone = 40; set.ec_str = 30; set.ec_lead = 35;
}
/* A factory setup from module/setups.h's table (the scene's defaults under it for what the table does not name). */
static void factory(uint32_t i)
{
    const setup_t *f = &SETUPS[i % N_SETUPS];
    uint32_t k;
    base_defaults();
    set.scene = f->scene;
    set.bass_seq = (uint8_t)(f->sequence % ARP_N_SEQS);
    scene_defaults();
    set.setup = (uint8_t)(i % N_SETUPS);
    set.tempo = f->tempo;
    for (k = 0; k < ARP_CHAIN; k++) set.chord[k] = f->chord[k];
    str_voice(f->strings);                       /* (a pad brings its own knobs: the table's over them) */
    set.str_oct = f->octave;
    if (f->attack != PAD_OWN) set.str_att = f->attack;
    if (f->release != PAD_OWN) set.str_rel = f->release;
    if (f->depth != PAD_OWN) set.str_ens = f->depth;
    if (f->phaser != PAD_OWN) set.str_ph = f->phaser;
    lead_set(f->lead);
    set.amb_arp = f->run != 0; set.phrase = f->phrase <= MD_BAND_PHRASES ? f->phrase : 0;
    set.hall = (uint8_t)(f->hall % N_HALLS);
    set.bass_patch = f->bass; set.bass_cut = f->bass_cut;
    set.rh_keys = f->rhythm ? (uint16_t)(1u << ((f->rhythm - 1u) % 10u)) : 0u;
    if (f->rhythm && f->rhythm2 && (f->rhythm2 > 10u) == (f->rhythm > 10u))   /* two keys held together */
        set.rh_keys = (uint16_t)(set.rh_keys | 1u << ((f->rhythm2 - 1u) % 10u));
    set.rh_section = f->rhythm > 10u; set.rh_xmask = (uint8_t)(f->extras | f->drums_off << 3); set.rh_extra = f->extras_level; set.rh_balance = f->balance;
    for (k = 0; k < MD_BAND_FX_EVENTS; k++) set.fx[k] = FX_PATTERNS[f->fx % N_FX_PATTERNS].ev[k];
    set.lvl[0] = f->strings_level; set.lvl[1] = f->lead_level; set.lvl[2] = f->bass_level; set.lvl[3] = f->drums_level;
    set.lvl_fx = f->box_level; set.lvl_wind = f->wind_level; set.wind_col = f->wind_colour;
    set.reverb = f->reverb; set.lead_rev = f->lead_reverb;
    set.ec_div = f->echo; set.ec_fb = f->echo_feedback; set.ec_tone = f->echo_tone; set.ec_str = f->echo_strings; set.ec_lead = f->echo_lead;
    set.motion = f->motion;
    set.phaser = (uint8_t)((f->lead_phaser > 10u ? 10u : f->lead_phaser) | (f->box_phaser > 10u ? 10u : f->box_phaser) << 4);
}
static void sanitize(void)                       /* a record or a bank from flash: in range before it is used */
{
    if (set.setup >= N_SETUPS) set.setup = 0;
    if (set.scene >= MD_BAND_SCENES) set.scene = MD_BAND_SCENE_AMBIENT;
    if (BACKING && SETUPS[set.setup].scene != MD_BAND_SCENE_BACKING) set.scene = SETUPS[set.setup].scene;   /* (it has no bass line) */
    if (SETUPS[set.setup].scene == MD_BAND_SCENE_BACKING) set.scene = MD_BAND_SCENE_BACKING;   /* (its sequences are an arrangement) */
    if (set.amb_arp > 1u) set.amb_arp = 1;
    if (set.lead_soft > LEAD_SWELL_KIND) set.lead_soft = 1;
    if (set.lead_soft == LEAD_SWELL_KIND) {
        if (set.lead_res > 100u) set.lead_res = 16;
        if (set.lead_glide > 100u) set.lead_glide = 0;
    }
    if (PH_LEAD > 10u) set.phaser = (uint8_t)((set.phaser & 0xf0u) | 10u);
    if (PH_BOX > 10u) set.phaser = (uint8_t)((set.phaser & 0x0fu) | 0xa0u);
    if (set.lead_soft == 3u && set.lead_sx >= MD_HARMONIC_SOUNDS) set.lead_sx = 0;
    if (set.lead_sx >= MD_SYNTHEX_PATCHES) set.lead_sx = (uint8_t)sx_ring;
    if (set.hall >= N_HALLS) set.hall = AMBIENT ? HALL_AMBIENT : HALL_BAND;
    for (uint32_t k = 0; k < MD_BAND_FX_EVENTS; k++) {
        md_band_fx_event_t *e = &set.fx[k];
        if (e->sound >= N_FX_SOUNDS || e->at >= MD_BAND_FX_SPAN || e->degree >= MD_BAND_FX_DEGREES || e->chance > 100u ||
            (e->how >= MD_BAND_FX_HOWS && !(k == 0 && !e->sound && fx_triplets())))
            *e = (md_band_fx_event_t){0, 0, 0, 0, 0};
    }
    if (set.run >= N_RUNS) set.run = 0;
    if (set.fx_speed < -4 || set.fx_speed > 4) set.fx_speed = 0;
    if (set.phrase > MD_BAND_PHRASES) set.phrase = 0;
    if (set.motion > 100u) set.motion = 50;
    if (set.lvl_wind > 100u) set.lvl_wind = 60;
    if (set.wind_col > 100u) set.wind_col = 45;
    if (set.lvl_fx > 100u) set.lvl_fx = 75;
    if (set.lead_rev > 100u) set.lead_rev = 60;
    if (set.setup >= N_SETUPS) set.setup = 0;
    if (set.page >= N_PAGES) set.page = PG_CHORDS;
    if (set.oct > 6u) set.oct = 3;
    if (set.tempo < 40u || set.tempo > 240u) set.tempo = 120;
    if (set.cursor >= ARP_CHAIN) set.cursor = 0;
    if (set.str_reg >= STR_VOICES) set.str_reg = 0;
    if (set.str_oct > 4u) set.str_oct = 1;
    if (set.ec_div > 6u) set.ec_div = 0;
    if (set.lead_patch >= ARP_N_PATCHES) set.lead_patch = 3;
    if (set.bass_patch >= ARP_N_PATCHES) set.bass_patch = 7;
    if (set.bass_seq >= ARP_N_SEQS) set.bass_seq = 1;
    for (uint32_t k = 0; k < ARP_CHAIN; k++) { set.chord[k].root %= 12u; if (set.chord[k].kind >= N_KINDS) set.chord[k].kind = CH_NONE; }
    set.rh_keys &= 0x3ffu;
}
static uint32_t keep_hash(const set_t *a, const seq_t *q);
static void notes_off(void);
static uint8_t scene_preview;                  /* a received scene stays in RAM until SAVE */
static uint32_t banner_t, banner_on;            /* a setup's banner: its name over the page for two seconds */
static uint8_t banner_shown = 0xffu;
static void setup_refresh(void)
{
    sq_step = sq_slot = 0;
    set.latch = 0;
    fx_own_kept = 0;
    sq_cur = 0; sec_cur = ord_cur = 0; order_hold = 0; undo_has = 0; line_rec = 0; latch_keys = 0;
    section = SEC_MAIN; section_next = section_from = 0xffu; key_next = key_from = 0;
    banner_t = H->ms(); banner_on = 1;
    todo |= G_SCENE | G_BANK | G_TEMPO | G_LEAD_SOUND | G_BASS_SOUND | G_STRINGS | G_DRUMS | G_FX | G_MIX | G_ECHO;
    touch();
}
static void setup_to(uint32_t i)                 /* another setup: everything sent again; a running band restarts */
{
    uint8_t page = set.page, oct = set.oct;
    i %= N_SETUPS;
    if (i == set.setup) return;
    if (!scene_preview) {
        if (keep_hash(&set, &sq) != kept[set.setup % N_SETUPS]) unsaved_others = 1;
        store.s[set.setup % N_SETUPS] = set;     /* its edits stay, until a power-off unless saved */
        sq_store.s[set.setup % N_SETUPS] = sq;
    }
    scene_preview = 0;
    if (running) { band(0); restart = 1; }
    set = store.s[i];
    set.setup = (uint8_t)i;
    sq = sq_store.s[i];
    sanitize();
    set.page = page; set.oct = oct;
    setup_refresh();
}
static void scene_to(uint32_t scene)             /* (the stress builds: a scene's defaults) */
{
    if (scene == set.scene) return;
    if (running) band(0);
    set.scene = (uint8_t)scene;
    scene_defaults();
    todo |= G_SCENE | G_BANK | G_TEMPO | G_LEAD_SOUND | G_BASS_SOUND | G_STRINGS | G_DRUMS | G_FX | G_MIX | G_ECHO;
    touch();
}
static struct { set_t set; seq_t sq; } record;   /* the settings record as it is saved: the settings, then the sequences */
/* ORS1 wraps the current little-endian 240-byte RR02 BLANK record with a version and an FNV-1a checksum.
 * The import is staged in the main loop, and only the complete file can change the working scene. */
#define SCENE_FILE_SIZE (8u + sizeof record)
static uint8_t scene_file[SCENE_FILE_SIZE];
static uint32_t scene_received;
enum { SCENE_IDLE, SCENE_RECEIVING, SCENE_LOADED };
static uint8_t scene_transfer;

static uint32_t scene_u32(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int scene_load(void)
{
    uint32_t checksum = 2166136261u;
    for (uint32_t k = 8; k < SCENE_FILE_SIZE; k++)
        checksum = (checksum ^ scene_file[k]) * 16777619u;
    if (scene_u32(scene_file) != 0x3153524fu || scene_u32(scene_file + 4) != checksum ||
        scene_u32(scene_file + 8) != SET_MAGIC)
        return 2;
    set_t incoming;
    seq_t sequence;
    for (uint32_t k = 0; k < sizeof incoming; k++) ((uint8_t *)&incoming)[k] = scene_file[8 + k];
    for (uint32_t k = 0; k < sizeof sequence; k++) ((uint8_t *)&sequence)[k] = scene_file[8 + sizeof incoming + k];
    if (incoming.setup != N_SETUPS - 1u || incoming.scene != MD_BAND_SCENE_BACKING || sequence.on != ARR_MARK)
        return 2;
    const uint8_t levels[] = {incoming.str_att, incoming.str_rel, incoming.str_ens, incoming.str_ph,
        incoming.rh_extra, incoming.rh_balance, incoming.lvl[0], incoming.lvl[1], incoming.lvl[2], incoming.lvl[3],
        incoming.reverb, incoming.ec_fb, incoming.ec_tone, incoming.ec_str, incoming.ec_lead};
    for (uint32_t k = 0; k < sizeof levels; k++) if (levels[k] > 100u) return 2;
    if (incoming.rh_section > 1u) return 2;

    if (set.setup != incoming.setup) setup_to(incoming.setup);
    else if (!scene_preview) {
        store.s[set.setup] = set;
        sq_store.s[set.setup] = sq;
    }
    notes_off();
    set = incoming;
    sq = sequence;
    sanitize();
    seq_sanitize(&sq, set.setup);
    set.page = PG_LEAD;
    scene_preview = 1;
    setup_refresh();
    H->log("orrery: scene loaded (not saved)");
    return 0;
}

static int scene_data(const uint8_t *p, uint32_t n)
{
    if (!n) return 1;
    if (p[0] == HB_FILE_END && n == 1u && scene_transfer == SCENE_LOADED) return 0;
    if (running || restart || snap.running) return 3;
    if (p[0] == HB_FILE_BEGIN) {
        scene_transfer = SCENE_IDLE;
        if (n != 9u || scene_u32(p + 1) != SCENE_FILE_SIZE || scene_u32(p + 5)) return 1;
        scene_received = 0;
        scene_transfer = SCENE_RECEIVING;
        return 0;
    }
    if (scene_transfer != SCENE_RECEIVING) return 1;
    if (p[0] == HB_FILE_DATA && n > 5u) {
        uint32_t at = scene_u32(p + 1), count = n - 5u;
        if (at > scene_received || count > sizeof scene_file - at) return 1;
        if (at < scene_received) {
            if (count > scene_received - at) return 1;
            for (uint32_t k = 0; k < count; k++) if (scene_file[at + k] != p[5 + k]) return 1;
            return 0;
        }
        for (uint32_t k = 0; k < count; k++) scene_file[at + k] = p[5 + k];
        scene_received += count;
        return 0;
    }
    if (p[0] != HB_FILE_END || n != 1u || scene_received != sizeof scene_file) return 1;
    int status = scene_load();
    scene_transfer = status ? SCENE_IDLE : SCENE_LOADED;
    return status;
}
static void record_save(void)
{
    set.magic = SET_MAGIC;
    record.set = set;
    record.sq = sq;
    H->save(&record, sizeof record);
}
static void save_all(void)                       /* SAVE: this setup's record, and every setup's in banks 1 and 2 */
{
    scene_preview = 0;
    record_save();
    store.s[set.setup % N_SETUPS] = set;
    store.magic = SETUPS_MAGIC;
    if (HB_HOST_HAS(H, bank_save_n) && H->bank_save_n(1, &store, sizeof store) < 0) H->log("orrery: no bank for the setups");
    sq_store.s[set.setup % N_SETUPS] = sq;
    sq_store.magic = SEQS_MAGIC;
    if (HB_HOST_HAS(H, bank_save_n) && H->bank_save_n(2, &sq_store, sizeof sq_store) < 0) H->log("orrery: no bank for the sequences");
    dirty = 0;
    for (uint32_t k = 0; k < N_SETUPS; k++) kept[k] = keep_hash(&store.s[k], &sq_store.s[k]);
    unsaved_others = 0;
    H->log("orrery: saved");
}
/* the wind plays while AMBIENT runs: the box swells it in and out (about a second) and sweeps it itself */
static void wind_sweep(void)
{
    int32_t want = wind_gust ? 100 : running && !(SEC.off & MD_BAND_LAYER_AIR) ? backing_level(set.lvl_wind) : 0;   /* (BAND setups: 0 unless they have wind) */
    if (want != wind_sent && !param(T_FX, MD_FX_WIND, want)) wind_sent = want;
}
/* Motion, as the records ride it by hand: while the band runs, the sequence's (or AMBIENT's bass's) cutoff opens
 * and closes once every eight bars, as far as the sequence's own sweep asks, and the strings' warming filter
 * breathes once every sixteen; the depth is set.motion. In an AMBIENT scene the strings' level swells too, as a
 * hand on a volume pedal: down and back once every four bars, to a quarter of the fader at MOTION 100 (-12 dB) and to
 * five eighths at 50 (-4 dB); without it a scene's mix moved 2 dB in sixteen bars. Main loop only, the rate from the
 * tempo; a value is sent only when it changes, and the bases go back when it stops. */
static int32_t wave(uint32_t t, uint32_t period)  /* a smooth wave, -1000..1000 (a parabola a half) */
{
    int32_t x = (int32_t)((t % period) * 2000u / period) - 1000;
    int32_t h = x < 0 ? -x : x;
    int32_t y = 4 * h * (1000 - h) / 1000;
    return x < 0 ? -y : y;
}
static void motion(void)
{
    const arp_patch_t *q = &ARP_PATCHES[set.bass_patch % ARP_N_PATCHES];
    int32_t base = (AMBIENT ? 34 + set.bass_cut : (int32_t)q->cutoff + set.bass_cut) + bright() * 3 / 10, bass = base, str = 745 + sq.macro[M_BRIGHT] * 4;
    static uint32_t was;
    if (running && !was) motion_t0 = H->ms();
    was = running;
    if (running && set.motion) {
        uint32_t quarters_m = (uint32_t)((uint64_t)(H->ms() - motion_t0) * set.tempo / 60u);   /* quarters x 1000 */
        int32_t depth = AMBIENT ? 18 : BACKING ? 30 : (int32_t)ARP_SEQS[set.bass_seq % ARP_N_SEQS].sweep * 9 / 10;
        int32_t w = wave(quarters_m + 24000u, 32000u);   /* starting closed: a quarter of the way past the top */
        depth = depth * set.motion / 100;
        bass = base - depth / 3 + depth * (w + 1000) / 2000;
        str += 230 * (int32_t)set.motion / 100 * wave(quarters_m + 48000u, 64000u) / 1000;
        swell_pm = AMBIENT ? 1000 - 750 * (int32_t)set.motion / 100 * (1000 - wave(quarters_m + 12000u, 16000u)) / 2000 : 1000;   /* from the top */
    } else swell_pm = 1000;
    bass = clamp8(bass, 0, 100);
    if (motion_bass >= 0 && bass > motion_bass + 2) bass = motion_bass + 2;   /* a section's or the ENERGY knob's step: */
    if (motion_bass >= 0 && bass < motion_bass - 2) bass = motion_bass - 2;   /* two a pass, a fifth of a second for it all */
    str = str > 990 ? 990 : str < 300 ? 300 : str;
    if (bass != motion_bass && !param(T_BASS, MD_ARP_CUTOFF, bass)) motion_bass = bass;
    if (str != motion_str && !param(T_STRINGS, MD_TARGET_INSERT_1 | MD_FILTER_CUTOFF, str)) motion_str = str;
    {   /* (the mixer smooths a level: a step of half a percent of the fader, some twenty a second at the most) */
        int32_t lvl = q15(level(0)) * swell_pm / 1000, d = lvl - swell_sent;
        if (swell_sent >= 0 && (d > 160 || d < -160 || (swell_pm == 1000 && d)) && !param(T_STRINGS, MD_TARGET_MIXER | MD_MIX_LEVEL, lvl)) swell_sent = lvl;
    }
}
static void reverb_room(void)                   /* outside render: the dock's room off, the module's reverb on */
{
#ifdef HB_HAS_FX_REVERB                         /* a host header with the processing section (fm1-dock 0.8 has no room) */
    if (HB_HOST_HAS(H, fx_reverb)) { H->fx_reverb(0, 0, 0, 0, 0); room_forced = 0; }
    else room_forced = 1;                       /* an old host: whatever room it has, we cannot turn it off */
#endif
}
static void band(uint32_t on)                   /* bass, chords and drums together: one clock, one start */
{
    if (on) {
        /* stopped launches select the first link at once; START plays all four tracks from bar 1 */
        if (command(MD_CMD_LAUNCH, T_BASS, 0, 0) || command(MD_CMD_LAUNCH, T_STRINGS, 0, 0) ||
            command(MD_CMD_LAUNCH, T_FX, 0, 0) ||
            command(MD_CMD_LAUNCH, T_LEAD, SONG_ON ? (uint8_t)(sq.song[0] - 1u) : 0u, 0)) return;   /* (the song's first sequence) */
        if (!command(MD_CMD_START, 0, 0, 0)) running = 1;
    } else if (!command(MD_CMD_STOP, 0, 0, 0)) running = 0;
}
static void schedule_links(void)                /* main loop: the next link as a next-bar launch, a bar early */
{
    static const uint8_t TRACKS[4] = {T_BASS, T_STRINGS, T_FX, T_LEAD};
    uint32_t k, bar = snap.position.quarter / 4u;
    if (!snap.running) return;
    /* each track from its own queued state, so a launch the ring refused for one is retried alone */
    for (k = 0; k < 4u; k++) {
        uint8_t t = TRACKS[k];
        if (t == T_LEAD && SONG_ON) {            /* the player's song: its next sequence at the bar line it starts on */
            int to = md_band_song_next(sq.song, sq.div, bar, snap.pattern[t], snap.queued[t]);
            if (to >= 0) (void)command(MD_CMD_LAUNCH, t, (uint8_t)to, 0);
            continue;
        }
        if (t == T_FX && !AMBIENT && !fx_triplets()) {
            if (snap.pattern[t] && !snap.queued[t]) (void)command(MD_CMD_LAUNCH, t, 0, 0);
            continue;
        }
        if (t == T_LEAD && !AMBIENT) continue;
        if (t == T_STRINGS && BACKING) continue;                 /* BACKING's chords are one pattern that turns alone */
        int next = md_band_next_link(&chain, bar, snap.pattern[t], snap.queued[t], snap.requested[t]);
        if (next >= 0) (void)command(MD_CMD_LAUNCH, t, (uint8_t)next, 0);
    }
}

/* ---- the runs: a key plays a quick sweep of tones through the chord's scale, one note a main-loop pass on H->ms()
 * (not the sequencer's grid; resynced when late, never a clump). Two at once: the lead's (LEAD + SELECT: a rise from
 * the key, two octaves; its top holds while the key does) and the effects box's (PARTS: the white keys, each a
 * gesture of the box's hits: up, down, up and back, a sparkle; to its end, whatever the key does). */
enum { SH_UP, SH_DOWN, SH_ARC, SH_SPARKLE };
#define GESTURE_DECAY_MS 500u                    /* a sequence's gesture: its struck sounds ring half a second at most
                                                 * (quick notes; four voices of the box, not all eight) */
typedef struct {
    uint8_t notes[RUN_MAX], n, i, vel, held, track, recipe;   /* T_LEAD: notes; T_FX: hits of the recipe */
    uint8_t sync;                               /* T_FX: its step is of the tempo (PARTS' speed leaves it alone) */
    md_source_id_t source;
    md_note_token_t token, *owner;              /* the lead's note sounding; the key's slot that started it */
    uint32_t next, step;
} run_t;
static run_t runs[3];                           /* 0 the lead's, 1 the effects box's, 2 the background scales */
static const uint16_t FX_PACE[9] = {400, 280, 200, 140, 100, 75, 55, 40, 30};   /* a step's percent, slow .. fast */
static uint32_t run_rng = 0x2545f491u;

/* the effects box's hit with the recipe's own macros (its factory preset: the drop's rise, the bubble's wobble, the
 * metal's ring) at a pitch; then the box's base sound and the pads' 72 again (one FIFO, in order: the hit snapshots
 * them, the background run's notes keep the base sound) */
static void fx_hit_decay(uint32_t recipe, uint32_t pitch, uint32_t vel, uint32_t decay_ms);
static void fx_hit(uint32_t recipe, uint32_t pitch, uint32_t vel) { fx_hit_decay(recipe, pitch, vel, 0); }
/* (decay_ms: a struck recipe's decay is that at most; 0, and the long recipes: their own) */
static void fx_hit_decay(uint32_t recipe, uint32_t pitch, uint32_t vel, uint32_t decay_ms)
{
    static const uint16_t ID[6] = {MD_FX_DECAY_MS, MD_FX_SWEEP_SEMITONES, MD_FX_SWEEP_MS, MD_FX_TONE, MD_FX_RESONANCE,
                                   MD_FX_MOD_DEPTH};
    md_command_t c = {.kind = MD_CMD_EVENT};
    int16_t own[6];                              /* decay ms, sweep st, sweep ms, tone, resonance, mod depth */
    uint32_t j;
    recipe %= MD_FX_RECIPES;
    md_electronic_fx_macros(recipe, own);
    if (decay_ms && recipe < MD_FX_WHISTLE && own[0] > (int16_t)decay_ms) own[0] = (int16_t)decay_ms;
    for (j = 0; j < 6u; j++) (void)param(T_FX, ID[j], own[j]);
    (void)param(T_FX, MD_FX_BASE_PITCH, (int32_t)(pitch > 127u ? 127u : pitch));
    c.event = (md_event_t){.kind = MD_EVENT_HIT, .track = T_FX, .source = MD_SOURCE_PANEL};
    c.event.data.hit.voice = (uint16_t)recipe;
    c.event.data.hit.velocity = (uint8_t)(vel > 0u && vel < 128u ? vel : 100u);
    (void)md_session_submit(&S, &c);
    (void)send_box();
    (void)param(T_FX, MD_FX_BASE_PITCH, 72);
}
/* the scale's pitch classes (bits from the root): the playing chord's, else the latched cursor's, else minor on the
 * key; style 0 pentatonic, 1 the seven-note scale, 2 the chord's tones; major on MAJ / MAJ7 */
static uint32_t run_scale(uint32_t note, uint32_t style, uint32_t *root)
{
    static const uint8_t SCALE[4][7] = {{0, 3, 5, 7, 10}, {0, 2, 4, 7, 9}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}};
    static const uint8_t SCALE_N[4] = {5, 5, 7, 7};
    uint32_t link = running ? playing_chord() : set.latch ? set.cursor : 0xffu, kind = CH_MIN, pcs = 0, k;
    *root = note % 12u;
    if (link < ARP_CHAIN && set.chord[link].kind != CH_NONE && set.chord[link].kind < N_KINDS) {
        *root = set.chord[link].root % 12u;
        kind = set.chord[link].kind;
    }
    if (style == 2u) {
        for (k = 0; k < 4u; k++) pcs |= 1u << (KIND_IV[kind][k] % 12u);
    } else {
        uint32_t i = style * 2u + (kind == CH_MAJ || kind == CH_MAJ7);
        for (k = 0; k < SCALE_N[i]; k++) pcs |= 1u << SCALE[i][k];
    }
    return pcs;
}
/* the run's notes: the scale's from the key up two octaves (up), the same down, up and back, or a sparkle of them */
static void run_shape(run_t *r, const uint8_t *up, uint32_t n, uint32_t shape)   /* up: the notes rising, n of them */
{
    uint32_t k;
    r->n = 0;
    for (k = 0; k < n; k++) {
        if (shape == SH_DOWN) r->notes[r->n++] = up[n - 1u - k];
        else if (shape != SH_SPARKLE) r->notes[r->n++] = up[k];
    }
    if (shape == SH_ARC)
        for (k = 1; k < n && r->n < RUN_MAX; k++) r->notes[r->n++] = up[n - 1u - k];
    if (shape == SH_SPARKLE && n)
        for (k = 0; k < (n > 6u ? 14u : n + 1u); k++) {
            uint32_t j;
            do { run_rng = run_rng * 1664525u + 1013904223u; j = (run_rng >> 16) % n; } while (k && up[j] == r->notes[k - 1u] && n > 1u);
            r->notes[r->n++] = up[j];
        }
}
static void run_fill(run_t *r, uint32_t note, uint32_t pcs, uint32_t root, uint32_t shape)
{
    uint8_t up[RUN_MAX];
    uint32_t n = 0, m;
    for (m = note; m <= note + 24u && m <= 127u && n < RUN_MAX; m++)
        if (pcs >> ((m + 12u - root) % 12u) & 1u) up[n++] = (uint8_t)m;
    run_shape(r, up, n, shape);
}
/* the lead's notes must each be heard: the 2600's glide off and the soft lead's slow swell short while a run plays,
 * the sound's own again after (the Synthex and HARMONIC have neither) */
static void run_crisp(uint32_t on)
{
    if (set.lead_soft >= 2u) return;
    (void)param(T_LEAD, MD_ARP_GLIDE, on ? 0 : set.lead_glide == 255u ? ARP_PATCHES[LEAD_BASE].glide : set.lead_glide);
    if (set.lead_soft == 1u) (void)param(T_LEAD, MD_ARP_AMP_ATTACK, on ? 8 : 55);
}
static void run_stop(run_t *r)
{
    if (r->track == T_LEAD) {
        if (r->token) (void)md_session_note_off(&S, T_LEAD, r->source, r->token);
        if (r->n) run_crisp(0);
    }
    r->token = 0;
    r->n = 0;
    r->owner = 0;
}
static void run_start(uint8_t note, uint8_t vel, md_source_id_t source, md_note_token_t *slot)   /* the lead's */
{
    run_t *r = &runs[0];
    uint32_t root, pcs = run_scale(note, (set.run - 1u) / 2u, &root);
    run_stop(r);
    r->track = T_LEAD;
    run_crisp(1);
    run_fill(r, note, pcs, root, SH_UP);
    r->i = 0;
    r->vel = vel ? vel : 100;
    r->held = 1;
    r->source = source;
    r->owner = slot;
    r->step = set.run & 1u ? 70u : 15000u / set.tempo;   /* FAST about 14 notes a second, else sixteenths */
    r->next = H->ms();
    *slot = 0;
}
static void run_key_up(md_note_token_t *slot)  /* the key that started the lead's let go: the top ends a step later */
{
    run_t *r = &runs[0];
    if (r->owner != slot) return;
    r->held = 0;
    r->owner = 0;
    if (r->i >= r->n) r->next = H->ms() + r->step;
}
static void run_tick1(run_t *r, uint32_t now)
{
    if (!r->n || (int32_t)(now - r->next) < 0) return;
    if (r->track == T_FX) {
        if (r->i >= r->n) { r->n = 0; return; }
        {   /* a sparkle's hits at random strengths; a fall fades a little to its foot */
            uint32_t v = r->vel;
            if (r->held == SH_SPARKLE) { run_rng = run_rng * 1664525u + 1013904223u; v = v * (55u + (run_rng >> 24) % 46u) / 100u; }
            fx_hit_decay(r->recipe, r->notes[r->i], v, r->sync ? GESTURE_DECAY_MS : 0u);
        }
        r->i++;
        {   /* the speed as it is now: SELECT turns a gesture that is playing too */
            uint32_t step = r->sync ? r->step : r->step * FX_PACE[(set.fx_speed + 4) % 9] / 100u;
            r->next = now - r->next > step ? now + step : r->next + step;
        }
        return;
    }
    if (r->token) (void)md_session_note_off(&S, T_LEAD, r->source, r->token);
    r->token = 0;
    if (r->i >= r->n) {                          /* the top, its key gone: done */
        if (!r->held) run_stop(r);
        return;
    }
    (void)md_session_note_on(&S, T_LEAD, r->source, r->notes[r->i], r->vel, 0, &r->token);
    r->i++;
    r->next = now - r->next > r->step ? now + r->step : r->next + r->step;
    if (r->i >= r->n && r->held) r->next = now + 0x7fffffffu;   /* the top: held until the key goes */
}
static void run_tick(void)                      /* main loop */
{
    uint32_t now = H->ms();
    run_tick1(&runs[0], now);
    run_tick1(&runs[1], now);
    run_tick1(&runs[2], now);
}

/* ---- the live chord: LATCH while stopped sounds the cursor's chord on the strings */
static void chord_stop(void)
{
    uint32_t i;
    for (i = 0; i < n_chord_on; i++) (void)md_session_note_off(&S, T_STRINGS, MD_SOURCE_PANEL, chord_token[i]);
    n_chord_on = 0;
}
static void chord_play(uint32_t link)
{
    const chord_t *c = &set.chord[link % ARP_CHAIN];
    uint32_t i;
    chord_stop();
    if (c->kind == CH_NONE || c->kind >= N_KINDS) return;
    for (i = 0; i < 4u; i++) {
        uint32_t n = 36u + 12u * set.str_oct + c->root + KIND_IV[c->kind][i];
        if (n > 108u) n = 108u;
        if (!md_session_note_on(&S, T_STRINGS, MD_SOURCE_PANEL, (uint8_t)n, 100, 0, &chord_token[n_chord_on])) n_chord_on++;
    }
}
static void chords_follow(void)                 /* main loop */
{
    static uint32_t was_running;
    if (was_running && !running) cur_link = 0xffu;   /* stopped: the latched chord sounds again */
    was_running = running;
    uint32_t want = running ? 0xfeu : set.latch ? set.cursor : 0xffu;   /* running: the patterns play the chords */
    if (running) cur_link = snap.pattern[T_BASS];
    if (want == 0xfeu) { if (n_chord_on) chord_stop(); return; }
    if (want == cur_link) return;
    cur_link = want;
    if (want == 0xffu) chord_stop();
    else chord_play(want);
}
static void notes_off(void)                     /* ARP: every live note from the panel and MIDI */
{
    uint32_t c;
    md_command_t r = {.kind = MD_CMD_EVENT};
    r.event = (md_event_t){.kind = MD_EVENT_SOURCE_RELEASE, .track = MD_ALL_TRACKS, .source = MD_SOURCE_PANEL};
    (void)md_session_submit(&S, &r);
    for (c = 0; c < 16u; c++) {
        r.event.source = (md_source_id_t)(MD_SOURCE_MIDI_BASE + c);
        (void)md_session_submit(&S, &r);
    }
    for (c = 0; c < 27u; c++) key_token[c] = 0;
    for (c = 0; c < 16u * 128u; c++) midi_token[c / 128u][c % 128u] = 0;
    n_chord_on = 0;
    cur_link = 0xffu;
    runs[0].token = 0;                          /* (released with the panel's and MIDI's notes) */
    run_stop(&runs[0]);
    run_stop(&runs[1]);
    run_stop(&runs[2]);
}

/* ---- FX SEQ: the effect sequence, the sixteen events the effects box plays by itself (band.h has what an event is) */
static const char *const FX_HOW_NAME[MD_BAND_FX_HOWS] = {"ONCE", "UP", "DOWN", "ARC", "SPARKLE"};
static const char *const FX_SOUND_NAME[N_FX_SOUNDS] = {"--", "DROP", "PING", "BUBBLE", "CHIRP", "METAL", "ZAP", "WHISTLE", "GULL",
                                                       "TWITTER", "BLEEPS", "WHOOSH", "SURF", "THUNDER"};
_Static_assert(N_FX_SOUNDS == MD_FX_RECIPES + 1u, "a sound for every recipe of the box");
#define FX_SPAN (AMBIENT ? MD_BAND_FX_SPAN : 64u)   /* its length in eighths: sixteen bars, BAND's loop eight */
static uint32_t fx_event_key(uint32_t degree)
{
    md_band_settings_t b;
    band_settings(&b);
    return md_band_fx_key(&b, degree);
}
static int fx_pattern_now(void)                 /* the factory pattern the sequence is, -1: the player's own */
{
    uint32_t p, k;
    if (fx_triplets()) return FXP_TRIPLETS;
    for (p = 0; p < FXP_TRIPLETS; p++) {
        for (k = 0; k < MD_BAND_FX_EVENTS; k++) {
            const md_band_fx_event_t *a = &set.fx[k], *b = &FX_PATTERNS[p].ev[k];
            if (a->sound != b->sound || (a->sound && (a->at != b->at || a->degree != b->degree || a->chance != b->chance || a->how != b->how))) break;
        }
        if (k == MD_BAND_FX_EVENTS) return (int)p;
    }
    return -1;
}
static void fx_gesture(const md_band_fx_event_t *e);
static void fx_audition(void)                   /* the event under the cursor, as the sequence will play it */
{
    const md_band_fx_event_t *e = &set.fx[fx_cur % MD_BAND_FX_EVENTS];
    if (e->sound && e->how) fx_gesture(e);
    else if (e->sound) fx_hit(e->sound - 1u, fx_event_key(e->degree), md_band_fx_velocity(e->sound));
}
static void fx_pattern_to(int32_t d)            /* ALGORITHM: the patterns, then YOURS (the sequence as it was edited) */
{
    int now = fx_pattern_now();
    int32_t v, top = BACKING ? FXP_TRIPLETS : FXP_TRIPLETS - 1;
    int32_t last_factory = top;
    uint32_t k;
    if (now < 0) { for (k = 0; k < MD_BAND_FX_EVENTS; k++) fx_own[k] = set.fx[k]; fx_own_kept = 1; }
    if (fx_own_kept) top++;
    v = (now < 0 ? top : now) + d;
    v = v < 0 ? 0 : v > top ? top : v;
    for (k = 0; k < MD_BAND_FX_EVENTS; k++) set.fx[k] = v <= last_factory ? FX_PATTERNS[v].ev[k] : fx_own[k];
    if ((now == FXP_TRIPLETS) != (v == FXP_TRIPLETS && BACKING)) todo |= G_FX | G_MIX | G_ECHO;
    todo |= G_BANK;
}
static uint32_t fx_bar(void)                    /* the bar of the sequence that plays, 0xff stopped */
{
    return running ? (snap.position.quarter / 4u) % (FX_SPAN / 8u) : 0xffu;
}

/* ---- a BACKING's bass patterns (the STEPS page; sq_cur: A to D). A step is a tone of whatever chord plays, so its
 * notes have no names of their own: they are shown, written and heard on one chord: the one that plays now, if it
 * plays this pattern; else, from the CHORDS page's cursor on (of the four), the first that plays this pattern, else
 * the first that is set. 0xff: no chord is set. */
#define LCUR (sq_cur & 3u)
static int8_t line_held = -1;                    /* the key that wrote the last step, while it is held (ARP: a tie) */
static uint32_t chord_now(void)                  /* the backing's chord that plays now (a held section's: the first) */
{
    return !running || cur_link >= MD_BAND_BACKING_CHORDS ? 0xffu : SEC.hold ? 0u : cur_link;
}
static uint32_t line_chord(void)
{
    uint32_t k, c = set.cursor < MD_BAND_BACKING_CHORDS ? set.cursor : 0u, now = chord_now();
    if (now < MD_BAND_BACKING_CHORDS && pat_of(now) == LCUR && set.chord[now].kind != CH_NONE && set.chord[now].kind < N_KINDS) return now;
    for (k = 0; k < MD_BAND_BACKING_CHORDS; k++, c = (c + 1u) % MD_BAND_BACKING_CHORDS)
        if (set.chord[c].kind != CH_NONE && set.chord[c].kind < N_KINDS && pat_of(c) == LCUR) return c;
    for (k = 0; k < MD_BAND_BACKING_CHORDS; k++, c = (c + 1u) % MD_BAND_BACKING_CHORDS)
        if (set.chord[c].kind != CH_NONE && set.chord[c].kind < N_KINDS) return c;
    return 0xffu;
}
static uint32_t line_step_at(uint32_t len)       /* the step of a pattern that long that the bar is at now */
{
    uint32_t q = snap.position.quarter % 4u, u = snap.position.unit;
    return (len == 12u ? q * 3u + u / (MD_UNITS_PER_QUARTER / 3u) : q * 4u + u / (MD_UNITS_PER_QUARTER / 4u)) % len;
}
static uint32_t line_playing(void)               /* the step of the pattern on the page that plays, 16: none */
{
    uint32_t now = chord_now();
    if (!snap.running || now >= MD_BAND_BACKING_CHORDS || pat_of(now) != LCUR) return MD_BAND_BASS_STEPS;
    return line_step_at(PAT_LEN(LCUR));
}
static void arr_edit(void)                       /* before a change to the arrangement: what OCT- brings back */
{
    if (!undo_has || H->ms() - undo_t > 2000u) { undo_sq = sq; undo_has = 1; }
    undo_t = H->ms();
}
static void arr_changed(void)                    /* after one: heard at once (a pattern), the levels with it */
{
    todo |= G_BANK | G_MIX | G_DRUMS;
    touch();
}
static void arr_undo(void)
{
    seq_t now = sq;
    uint32_t k;
    if (!undo_has) return;
    sq = undo_sq;
    for (k = 0; k < 3u; k++) sq.macro[k] = now.macro[k];   /* (the PLAY page's knobs are not the arrangement's) */
    undo_sq = now;
    undo_t = H->ms() - 3000u;                    /* (the next change is a new run) */
    sq_step = (uint8_t)(sq_step % PAT_LEN(LCUR));
    arr_changed();
}
static void arr_factory(void)                    /* the whole arrangement as the factory has it */
{
    arr_edit();
    sq.on = 0;
    seq_sanitize(&sq, set.setup);
    sq_step = 0;
    arr_changed();
}
static void line_write(uint32_t step)            /* a step (0: a rest) at the cursor, and on to the next */
{
    arr_edit();
    PAT(LCUR)[sq_step % PAT_LEN(LCUR)] = (uint8_t)step;
    sq_step = (uint8_t)((sq_step + 1u) % PAT_LEN(LCUR));
    todo |= G_BANK;
    touch();
}
static void line_copy(void)                      /* OCT+: A into this one (into A: B), its length too */
{
    uint32_t k, to = LCUR, from = LCUR ? 0u : 1u;
    arr_edit();
    for (k = 0; k < MD_BAND_BASS_STEPS; k++) PAT(to)[k] = PAT(from)[k];
    pat_len_set(to, PAT_LEN(from));
    sq_step = (uint8_t)(sq_step % PAT_LEN(to));
    arr_changed();
}
static uint32_t line_tie(void)                   /* ARP with the key still down: the step before, held on */
{
    uint32_t len = PAT_LEN(LCUR);
    uint8_t before = PAT(LCUR)[(sq_step + len - 1u) % len];
    return before & MD_BAND_ROLE_MASK ? (uint32_t)(before & (MD_BAND_ROLE_MASK | MD_BAND_ROLE_DOWN)) | MD_BAND_ROLE_TIE : 0u;
}
/* A key writes its note: the first key of the chord's root on the keyboard is the root, the keys from there the two
 * octaves over it, the ones to its left the octave under it (the OCT buttons are not the octave's here). A tone of the
 * chord is kept as its role, so it follows the chords; any other as its semitones over the root (an octave down for
 * the ones under it). Stopped, the bass plays it as the line will. */
static void line_key(int32_t k, int32_t vel)     /* k 0 .. 26 the panel's keys; -5 .. -1 and 27 .. 31 an SMK-37's outer ones */
{
    uint32_t c = line_chord(), step;
    md_note_token_t *slot = k >= 0 && k < 27 ? &key_token[k] : &outer_token[k < 0 ? k + 5 : k - 22];
    int32_t rel;
    uint32_t down = 0;
    int key;
    if (c == 0xffu || k < -5 || k > 31) return;
    rel = k - (int32_t)((set.chord[c].root % 12u + 12u - (29u + 12u * set.oct) % 12u) % 12u);   /* from the keyboard's first key of the root */
    if (rel < 0) down = MD_BAND_ROLE_DOWN;       /* left of it: under the root */
    while (rel < 0) rel += 12;
    while (rel > 23) rel -= 12;
    step = md_band_role_of(set.chord[c].kind, (uint32_t)rel) | down;
    key = md_band_bass_key(set.chord[c].root, set.chord[c].kind, step);
    if (line_rec && running) {                   /* REC: where the bar is now, to the nearest step (line_record) */
        uint32_t len = PAT_LEN(LCUR), unit = (snap.position.quarter % 4u) * MD_UNITS_PER_QUARTER + snap.position.unit;
        uint32_t span = len == 12u ? MD_UNITS_PER_QUARTER / 3u : MD_UNITS_PER_QUARTER / 4u;
        arr_edit();
        PAT(LCUR)[((unit + span / 2u) / span) % len] = (uint8_t)step;
        todo |= G_BANK;
        touch();
        return;
    }
    line_write(step);
    if (k >= 0 && k < 27) line_held = (int8_t)k;
    if (running || key < 0) return;              /* (running: the line plays it when it comes round) */
    if (*slot) (void)md_session_note_off(&S, k >= 0 && k < 27 ? key_track[k] : T_BASS, MD_SOURCE_PANEL, *slot);
    *slot = 0;
    if (k >= 0 && k < 27) key_track[k] = T_BASS;
    (void)md_session_note_on(&S, T_BASS, MD_SOURCE_PANEL, (uint8_t)key, (uint8_t)(vel > 0 && vel < 128 ? vel : 100), 0, slot);
}
/* an SMK-37's outer keys come as MIDI notes that go on from the panel's keys (octave_tell): the place of a note among
 * the 37, -5 .. 31, or 99 when it is none of the outer ten */
static int32_t outer_key(uint32_t note)
{
    int32_t k = (int32_t)note - (int32_t)(29u + 12u * set.oct);
    return smk && ((k >= -5 && k < 0) || (k >= 27 && k <= 31)) ? k : 99;
}
/* KNOB1 the note (a semitone a click; one under the root a rest, then the octave under it), KNOB2 the step's mark
 * (none, TIE, ACCENT, both), KNOB3 the gate of the bass's notes, KNOB4 the pattern's length (8, 12 eighth triplets,
 * or 16: the steps past the length are kept) */
static void line_knob(uint32_t k, int32_t d)
{
    uint8_t *v = &PAT(LCUR)[sq_step % PAT_LEN(LCUR)];
    uint32_t c = line_chord();
    if (k == 0 && c == 0xffu) return;
    arr_edit();
    if (k == 0) {                                /* the places: -13 .. -2 the octave under the root, -1 a rest, 0 .. 23 */
        int32_t iv = md_band_role_interval(set.chord[c].kind, *v), at = iv < 0 ? -1 : iv - (*v & MD_BAND_ROLE_DOWN ? 12 : 0);
        int32_t to = (at < 0 && iv >= 0 ? at - 1 : at) + d;
        to = to < -13 ? -13 : to > 23 ? 23 : to;
        *v = to == -1 ? 0u : (uint8_t)((to < 0 ? md_band_role_of(set.chord[c].kind, (uint32_t)(to + 13)) | MD_BAND_ROLE_DOWN
                                                : md_band_role_of(set.chord[c].kind, (uint32_t)to)) | (*v & (MD_BAND_ROLE_TIE | MD_BAND_ROLE_ACCENT)));
    }
    else if (k == 1) {
        int32_t m = (*v & MD_BAND_ROLE_TIE ? 1 : 0) + (*v & MD_BAND_ROLE_ACCENT ? 2 : 0) + d;
        m = m < 0 ? 0 : m > 3 ? 3 : m;
        if (*v & MD_BAND_ROLE_MASK) *v = (uint8_t)((*v & MD_BAND_ROLE_MASK) | (m & 1 ? MD_BAND_ROLE_TIE : 0u) | (m & 2 ? MD_BAND_ROLE_ACCENT : 0u));
    }
    else if (k == 2) LINE_GATE = clamp8((int32_t)LINE_GATE + 5 * d, 10, 100);
    else {                                       /* 8, 12, 16 */
        int32_t at = PAT_LEN(LCUR) == 8u ? 0 : PAT_LEN(LCUR) == 12u ? 1 : 2;
        at = at + d < 0 ? 0 : at + d > 2 ? 2 : at + d;
        pat_len_set(LCUR, at == 0 ? 8u : at == 1 ? 12u : 16u);
        sq_step = (uint8_t)(sq_step % PAT_LEN(LCUR));
    }
    todo |= G_BANK;
}

/* ---- a BACKING's sections and their order (the SECTIONS page) */
/* the order's section for a bar from the start (-1: there is no order), and its entry */
static uint32_t entry_bars(uint8_t o)            /* an order entry's bars: times round the chords; a held section's: chords */
{
    uint32_t loop = chain.total_bars ? chain.total_bars : 8u;
    return ((o >> 2 & 15u) + 1u) * (sec_of(o & 3u).hold ? chord_bars() : loop);
}
static int order_at_bar(uint32_t bar, uint32_t *slot)
{
    uint32_t n = 0, total = 0, k;
    while (n < ORDER_SLOTS && (*order_at(n) & 0x80u)) total += entry_bars(*order_at(n++));
    if (!n) return -1;
    bar %= total;
    for (k = 0; k + 1u < n; k++) {
        uint32_t len = entry_bars(*order_at(k));
        if (bar < len) break;
        bar -= len;
    }
    if (slot) *slot = k;
    return (int)(*order_at(k) & 3u);
}

static void play_toggle(void)
{
    if (!running && ORDER_ON) {                 /* start with the order's first section */
        int first = order_at_bar(0, 0);
        order_hold = 0;
        if (first >= 0 && (uint32_t)first != section) {
            section = (uint8_t)first;
            section_next = section_from = 0xffu;
            todo |= G_BANK | G_MIX | G_DRUMS;
            restart = 1;
            return;
        }
    }
    band(!running);
}
/* the white keys: STRINGS, BASS, DRUMS, AIR in or out of the section under the cursor, then the bass's pattern (A or
 * B), HOLD (the chords wait on the first), and the tambourine */
static void sections_key(uint32_t k)
{
    sec_t e = sec_of(sec_cur);
    int32_t w = k < 27u ? WHITE[k] : -1;
    if (w < 0 || w > 6) return;
    arr_edit();
    if (w < 4) e.off ^= (uint8_t)(1u << w);
    else if (w == 4) e.bass_b = !e.bass_b;
    else if (w == 5) e.hold = !e.hold;
    else e.extras ^= X_TAMBOURINE;
    sec_put(sec_cur, e);
    arr_changed();
}
static void sections_knob(uint32_t k, int32_t d) /* ENERGY; the order: its entry, the entry's section, how many times */
{
    uint8_t *o = order_at(ord_cur);
    if (k == 1) { ord_cur = clamp8((int32_t)ord_cur + d, 0, ORDER_SLOTS - 1); return; }
    arr_edit();
    if (k == 0) {
        sec_t e = sec_of(sec_cur);
        e.energy = (int8_t)((int32_t)clamp8(e.energy + 60 + 5 * d, 0, 120) - 60);
        sec_put(sec_cur, e);
    } else if (k == 2) {                         /* none, INTRO .. OUTRO */
        int32_t to = (*o & 0x80u ? (int32_t)(*o & 3u) + 1 : 0) + d;
        to = to < 0 ? 0 : to > (int32_t)N_SECTIONS ? (int32_t)N_SECTIONS : to;
        *o = to ? (uint8_t)(0x80u | (*o & 0x80u ? *o & 0x3cu : 0u) | (uint32_t)(to - 1)) : 0u;
    } else if (*o & 0x80u) *o = (uint8_t)((*o & 0x83u) | (uint32_t)clamp8((int32_t)(*o >> 2 & 15u) + d, 0, 15) << 2);
    arr_changed();
}
static void order_switch(uint32_t on)            /* on with no order yet: the section under the cursor, once round */
{
    arr_edit();
    ARR_MORE = (uint8_t)(on ? ARR_MORE | 0x80u : ARR_MORE & ~0x80u);
    if (on && !(*order_at(0) & 0x80u)) *order_at(0) = (uint8_t)(0x80u | sec_cur % N_SECTIONS);
    order_hold = 0;
    arr_changed();
}

/* ---- the screen */
/* the key: the first chord's root and whether it is minor or major, d semitones on */
static char *key_name(char *p, int32_t d)
{
    uint32_t k;
    if (set.scene == MD_BAND_SCENE_BAND) return put_s(p, "-");   /* (BAND's bass line has a key of its own) */
    for (k = 0; k < ARP_CHAIN; k++) if (set.chord[k].kind != CH_NONE && set.chord[k].kind < N_KINDS) break;
    if (k == ARP_CHAIN) return put_s(p, "-");
    p = put_s(p, NOTE_NAME[(uint32_t)((int32_t)set.chord[k].root + d % 12 + 24) % 12u]);
    switch (set.chord[k].kind) {
    case CH_MIN: case CH_MIN7: case CH_MIN9: return put_s(p, " MIN");
    case CH_MAJ: case CH_MAJ7: case CH_ADD9: return put_s(p, " MAJ");
    default: return p;
    }
}
/* main loop: the section asked for and a change of key go into the patterns for the next bar line. While the band
 * runs that is done in the bar's last beat, so what is asked up to then lands on the line and a later turn of the
 * knob waits a bar; one bank at a time is on its way to the session. Stopped: at once. */
static int order_at_bar(uint32_t bar, uint32_t *slot);
static void arrange(void)
{
    uint32_t k;
    if ((section_from != 0xffu || key_from) && (!running || (int32_t)(snap.position.quarter / 4u - land_bar) >= 0)) {
        section_from = 0xffu; key_from = 0;      /* the line is reached: it plays */
    }
    if (ORDER_ON && !order_hold && section_next == 0xffu && section_from == 0xffu) {   /* the order: the next bar's section */
        int want = order_at_bar(running ? snap.position.quarter / 4u + 1u : 0u, 0);
        if (want >= 0 && (uint32_t)want != section) section_next = (uint8_t)want;
    }
    if (section_next == 0xffu && !key_next) return;
    if (running && (section_from != 0xffu || key_from)) return;   /* one change on its way at a time */
    if (running && (snap.position.quarter % 4u != 3u || (todo & (G_BANK | G_BANK_BAR)) || (md_session_pending(&S) & 1u))) return;
    if (running) land_bar = snap.position.quarter / 4u + 1u;
    if (section_next != 0xffu) {
        if (running) section_from = section;
        section = (uint8_t)(section_next % N_SECTIONS); section_next = 0xffu;
    }
    if (key_next) {
        for (k = 0; k < ARP_CHAIN; k++) set.chord[k].root = (uint8_t)((uint32_t)((int32_t)set.chord[k].root + key_next % 12 + 24) % 12u);
        if (running) key_from = key_next;
        key_next = 0;
        touch();
    }
    todo |= (running ? G_BANK_BAR : G_BANK) | G_MIX | G_DRUMS;
}
static void section_ask(uint32_t to)             /* for the next bar line; the one playing: nothing waits */
{
    to %= N_SECTIONS;
    order_hold = 1;                              /* (by hand: the order waits for the next PLAY) */
    section_next = to == section ? 0xffu : (uint8_t)to;
}
static void section_step(int32_t d)              /* from the one asked for, or the one playing */
{
    section_ask(clamp8((int32_t)(section_next != 0xffu ? section_next : section) + d, 0, N_SECTIONS - 1));
}
static void key_step(int32_t d)                  /* the key, a semitone a step, from the next bar line (not BAND's) */
{
    if (set.scene != MD_BAND_SCENE_BAND) key_next = (int8_t)((int32_t)clamp8(key_next + 11 + d, 0, 22) - 11);
}
static void draw_knobs(const char *const name[4], const char *const val[4], const uint8_t bar[4], const uint8_t lit[4])
{
    uint32_t k;
    for (k = 0; k < 4u; k++) {
        int32_t x = 4 + (int32_t)k * 59;
        H->fill(x, 56, 56, 72, C_BLACK);
        H->text(x, 56, 56, 0, name[k], C_GREY, 1);
        H->text(x, 78, 56, 0, val[k], lit[k] ? C_WHITE : C_GREY, 1);
        H->fill(x + 2, 104, 52, 6, C_DIM);
        H->fill(x + 2, 104, (int32_t)(bar[k] > 100u ? 100u : bar[k]) * 52 / 100, 6, lit[k] ? C_ACC : C_DIM);
    }
}
static uint32_t keep_hash(const set_t *a, const seq_t *q)   /* what SAVE keeps of a setup (not where the panel stands) */
{
    const uint8_t *b = (const uint8_t *)a;
    uint32_t i, h = 2166136261u;
    for (i = 8; i < sizeof *a; i++) h = (h ^ b[i]) * 16777619u;
    b = (const uint8_t *)q;
    for (i = 0; i < sizeof *q; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}
static uint32_t unsaved(void) { return unsaved_others || keep_hash(&set, &sq) != kept[set.setup % N_SETUPS]; }
static void draw_head(void)
{
    char t[20], *p;
    H->fill(0, 0, 240, 48, C_BLACK);
    p = put_u(t, set.setup + 1u); p = put_s(p, " "); put_s(p, SETUP_NAME);
    H->text(4, 2, 150, 0, t, C_ACC, 0);
    p = put_u(t, set.tempo); put_s(p, running ? " RUN" : " BPM");
    H->text(150, 2, 86, 0, t, running ? C_ACC : C_GREY, 2);
    static const char *const LINE_NAME[N_PATS] = {"BASS A", "BASS B", "BASS C", "BASS D"};
    H->text(4, 24, 120, 0, !BACKING ? PAGE_NAME[set.page] : set.page == PG_STEPS ? LINE_NAME[LCUR] :
            set.page == PG_SONG ? "SECTIONS" : PAGE_NAME[set.page], C_CREAM, 0);
    if (room_forced) H->text(124, 24, 112, 0, "GLOBAL ROOM", C_GREY, 1);   /* the host's room we cannot turn off */
    else if (solo_track < MD_TRACKS) {
        p = put_s(t, "SOLO "); put_s(p, PART_NAME[solo_track]);
        H->text(124, 24, 112, 0, t, C_ACC, 1);
    } else if (sweep_cut < 990 || sweep_res > 0) {
        p = put_s(t, "SWEEP "); put_u(p, (uint32_t)sweep_cut / 10u);
        H->text(124, 24, 112, 0, t, C_ACC, 1);
    } else if (set.page != PG_PLAY && (section_next != 0xffu || section_from != 0xffu)) {   /* asked from another page (an SMK-37's < >, a pad) */
        p = put_s(t, "> "); put_s(p, SECTION_NAME[(section_next != 0xffu ? section_next : section) % N_SECTIONS]);
        H->text(124, 24, 112, 0, t, C_ACC, 1);
    } else if (set.page != PG_PLAY && section != SEC_MAIN) H->text(124, 24, 112, 0, SECTION_NAME[section % N_SECTIONS], C_CREAM, 1);
    else if (unsaved()) H->text(124, 24, 112, 0, "NOT SAVED YET", C_CREAM, 1);   /* (SAVE keeps every setup) */
    else H->text(124, 24, 112, 0, "PRESETS: SETUP", C_GREY, 1);
    H->fill(0, 46, 240, 2, C_DIM);
}
static void box(int32_t x, int32_t y, uint16_t col)   /* a step's or a slot's frame, 27 by 18, over its text */
{
    H->fill(x, y, 27, 2, col); H->fill(x, y + 16, 27, 2, col);
    H->fill(x, y, 2, 18, col); H->fill(x + 25, y, 2, 18, col);
}
static void draw_body(uint32_t full)
{
    static const char *const K_STR[4] = {"ATTACK", "RELEASE", "CHORUS", "PHASER"}, *const K_PAD[4] = {"ATTACK", "RELEASE", "DEPTH", "TONE"}, *const K_LEAD[4] = {"CUTOFF", "RESO", "GLIDE", "LEVEL"},
        *const K_BASS[4] = {"CUTOFF", "SWEEP", "TEMPO", "LEVEL"}, *const K_DRUM[4] = {"TEMPO", "LEVEL", "BALANCE", "EXTRAS"},
        *const K_CHORD[4] = {"ROOT", "KIND", "OCTAVE", "STRINGS"}, *const K_MIX[4] = {"STRINGS", "LEAD", "BASS", "DRUMS"},
        *const K_ECHO[4] = {"FEEDBK", "TONE", "STRINGS", "LEAD"};
    char v[4][12], line[40], *p;
    const char *vals[4] = {v[0], v[1], v[2], v[3]};
    uint8_t bar[4] = {0, 0, 0, 0}, lit[4] = {1, 1, 1, 1};
    uint32_t k;
    (void)full;
    H->fill(0, 128, 240, 112, C_BLACK);
    switch (set.page) {
    case PG_STRINGS:
        put_u(v[0], set.str_att); put_u(v[1], set.str_rel);
        if (set.str_ens) put_u(v[2], set.str_ens); else put_s(v[2], "OFF");
        if (set.str_ph) put_u(v[3], set.str_ph); else put_s(v[3], "OFF");
        bar[0] = set.str_att; bar[1] = set.str_rel; bar[2] = set.str_ens; bar[3] = set.str_ph; lit[2] = set.str_ens != 0; lit[3] = set.str_ph != 0;
        if (STR_ENS) {                           /* an ENSEMBLE pad: the fourth knob is its tone */
            put_u(v[3], set.str_ph); lit[3] = 1;
            draw_knobs(K_PAD, vals, bar, lit);
            H->text(4, 136, 232, 0, ENS_PRESETS[STR_PAD].name, C_WHITE, 0);
            H->text(4, 200, 232, 0, "ALGO VOICE   ENSEMBLE PAD", C_GREY, 1);
            break;
        }
        draw_knobs(K_STR, vals, bar, lit);
        p = put_s(line, REG_NAME[set.str_reg % EM_N_REG]); p = put_s(p, "   COLOR "); put_s(p, set.str_col ? "ON" : "OFF");
        H->text(4, 136, 232, 0, line, C_WHITE, 0);
        H->text(4, 200, 232, 0, "ALGO VOICE   FX COLOR", C_GREY, 1);
        break;
    case PG_LEAD: {
        const arp_patch_t *q = &ARP_PATCHES[LEAD_BASE];
        put_i(v[0], set.lead_cut); put_u(v[1], set.lead_res == 255u ? q->reso : set.lead_res);
        put_u(v[2], set.lead_glide == 255u ? q->glide : set.lead_glide); put_u(v[3], set.lvl[1]);
        bar[0] = (uint8_t)(50 + set.lead_cut); bar[1] = set.lead_res == 255u ? q->reso : set.lead_res; bar[2] = set.lead_glide == 255u ? q->glide : set.lead_glide; bar[3] = set.lvl[1];
        draw_knobs(K_LEAD, vals, bar, lit);
        p = put_u(line, lead_pos()); p = put_s(p, "/"); p = put_u(p, N_LEAD_SOUNDS - 1u); p = put_s(p, "  ");
        lead_name(p);
        H->text(4, 136, 232, 0, line, C_WHITE, 0);
        if (set.run) { p = put_s(line, "RUN "); p = put_s(p, RUN_NAME[set.run % N_RUNS]); put_s(p, "  (SELECT)"); }
        else put_s(line, "KEYS PLAY LEAD  SELECT RUN");
        H->text(4, 158, 232, 0, line, C_ACC, 1);
        p = put_s(line, "KEYS FROM F"); p = put_u(p, set.oct + 1u); put_s(p, "  (OCT- / OCT+)");
        H->text(4, 178, 232, 0, line, C_CREAM, 1);
        H->text(4, 200, 232, 0, smk ? "KNOB BANK: PLAY CONTROLS" : "ALGO THE SOUND", C_GREY, 1);
        break;
    }
    case PG_BASS: {
        const arp_patch_t *q = &ARP_PATCHES[set.bass_patch % ARP_N_PATCHES];
        const arp_seq_t *s = &ARP_SEQS[set.bass_seq % ARP_N_SEQS];
        put_i(v[0], set.bass_cut); put_s(v[1], "--"); put_u(v[2], set.tempo); put_u(v[3], set.lvl[2]);
        bar[0] = (uint8_t)(50 + set.bass_cut); bar[2] = (uint8_t)((set.tempo - 40u) * 100u / 200u); bar[3] = set.lvl[2];
        lit[1] = 0;                             /* the sweep is not in this version: shown off, not pretended */
        if (BACKING) {                           /* a backing: the knob is its line's swing */
            static const char *const K_BACK[4] = {"CUTOFF", "SWING", "TEMPO", "LEVEL"};
            put_u(v[1], SWING); bar[1] = (uint8_t)((SWING - 50u) * 4u); lit[1] = SWING > 50u;
            draw_knobs(K_BACK, vals, bar, lit);
        } else
        draw_knobs(K_BASS, vals, bar, lit);
        p = put_s(line, "P"); p = put_u(p, set.bass_patch + 1u); p = put_s(p, " "); put_s(p, q->name);
        H->text(4, 136, 232, 0, line, C_WHITE, 0);
        if (BACKING) {                           /* its line: the roles, a bar of sixteenths (accents and ties not shown;
                                                  * + a note that is no tone of the chord) */
            static const char ROLE[8] = "-R3578--";
            uint32_t now = chord_now(), pt = pat_of(now < MD_BAND_BACKING_CHORDS ? now : 0u), len = PAT_LEN(pt);
            p = line;
            for (k = 0; k < MD_BAND_BASS_STEPS; k++) {   /* (in beats: four sixteenths or three triplets) */
                if (k && !(k % (len == 12u ? 3u : 4u))) *p++ = ' ';
                if (k >= len) break;
                *p++ = (PAT(pt)[k] & MD_BAND_ROLE_MASK) >= MD_BAND_ROLE_SEMI ? '+' : ROLE[PAT(pt)[k] & 7u];
            }
            *p = 0;
        } else {
            p = put_s(line, "S"); p = put_u(p, set.bass_seq + 1u); p = put_s(p, " "); p = put_s(p, s->name);
            if (s->n_chain) { p = put_s(p, "  "); p = put_u(p, s->n_chain); put_s(p, " LINKS"); }
        }
        H->text(4, 158, 232, 0, line, C_BLUE, 0);
        H->text(4, 200, 232, 0, AMBIENT ? "ALGO PATCH   KEYS PLAY IT" : BACKING ? "ALGO PATCH  SEQ TWICE: LINE" : "ALGO PATCH  SELECT SEQ  PLAY", C_GREY, 1);
        break;
    }
    case PG_DRUMS: {
        uint32_t down = 0, one = 10;
        put_u(v[0], set.tempo); put_u(v[1], set.lvl[3]); put_u(v[2], set.rh_balance); put_u(v[3], set.rh_extra);
        bar[0] = (uint8_t)((set.tempo - 40u) * 100u / 200u); bar[1] = set.lvl[3]; bar[2] = set.rh_balance; bar[3] = set.rh_extra;
        draw_knobs(K_DRUM, vals, bar, lit);
        for (k = 0; k < 10u; k++) if (set.rh_keys >> k & 1u) { down++; one = k; }
        p = line;
        if (!down) p = put_s(p, "NO KEY");
        else if (down > 2u) { p = put_u(p, down); p = put_s(p, " RHYTHMS"); }
        else for (k = 0; k < 10u; k++) if (set.rh_keys >> k & 1u) {   /* one, or two with a + between */
            const char *nm = mp_rhythm(set.rh_section, k)->name;
            if (p != line) p = put_s(p, " + ");
            while (*nm) { char c = *nm++; *p++ = c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
            *p = 0;
        }
        (void)one;
        p = put_s(p, down == 2u ? "  " : "   LEVER "); put_s(p, set.rh_section ? "B" : "A");
        H->text(4, 136, 232, 0, line, C_WHITE, down == 2u);   /* (two names: the small letters) */
        p = put_s(line, "TAMB "); p = put_s(p, set.rh_xmask & 1u ? "ON " : "OFF"); p = put_s(p, "  GUIRO "); p = put_s(p, set.rh_xmask & 2u ? "ON " : "OFF");
        p = put_s(p, "  QUIJ "); put_s(p, set.rh_xmask & 4u ? "ON" : "OFF");
        H->text(4, 158, 232, 0, line, C_GREY, 0);
        if (report.drum_moved || (set.rh_xmask & 2u)) {   /* what the v1 grid cannot keep: say so */
            p = line;
            if (report.drum_moved) { p = put_u(p, report.drum_moved); p = put_s(p, " HITS ON 32NDS "); }
            if (set.rh_xmask & 2u) put_s(p, "GUIRO 1/4 S");   /* one scrape length, not the machine's three */
            H->text(4, 178, 232, 0, line, C_GREY, 1);
        }
        {   /* the machine's five parts: white plays, grey is left out (the black keys C# D# F# G# A#) */
            static const char *const PART[5] = {"BASS", "SNARE", "HATS", "LOW", "HIGH"};
            for (k = 0; k < 5u; k++) H->text(5 + 46 * (int)k, 116, 46, 0, PART[k], set.rh_xmask >> (3u + k) & 1u ? C_GREY : C_WHITE, 1);
        }
        H->text(4, 192, 232, 0, "HOLD A KEY, ADD ANOTHER", C_GREY, 1);
        H->text(4, 206, 232, 0, "KEYS: RHYTHMS, PARTS  OCT A/B", C_GREY, 1);
        break;
    }
    case PG_CHORDS: {
        static const char *const K_CHORD_B[4] = {"ROOT", "KIND", "OCTAVE", "BASS"};
        const chord_t *c = &set.chord[set.cursor];
        put_s(v[0], NOTE_NAME[c->root % 12u]); put_s(v[1], KIND_NAME[c->kind % N_KINDS]); put_u(v[2], set.str_oct); put_u(v[3], set.lvl[0]);
        bar[0] = (uint8_t)(c->root * 100u / 11u); bar[1] = (uint8_t)(c->kind * 100u / (N_KINDS - 1u)); bar[2] = (uint8_t)(set.str_oct * 25u); bar[3] = set.lvl[0];
        lit[0] = lit[1] = c->kind != CH_NONE;
        if (BACKING) {                           /* the bass's pattern on this chord (the four: A..D) */
            uint32_t pt = set.cursor < MD_BAND_BACKING_CHORDS ? CHORD_PAT(set.cursor) : 0u;
            v[3][0] = set.cursor < MD_BAND_BACKING_CHORDS ? (char)('A' + pt) : '-'; v[3][1] = 0;
            bar[3] = (uint8_t)(pt * 33u); lit[3] = pt != 0u;
        }
        draw_knobs(BACKING ? K_CHORD_B : K_CHORD, vals, bar, lit);
        for (k = 0; k < ARP_CHAIN; k++) {       /* the eight links: root and kind, the cursor and the one playing */
            int32_t x = 4 + (int32_t)k * 29;
            const chord_t *d = &set.chord[k];
            uint16_t col = running && k == playing_chord() ? C_ACC : AMBIENT || k < chain.links ? C_WHITE : C_GREY;
            H->fill(x, 132, 27, 36, k == set.cursor ? C_BLUE : C_DIM);
            H->fill(x + 2, 134, 23, 32, C_BLACK);
            H->text(x, 134, 27, 0, d->kind == CH_NONE ? "-" : NOTE_NAME[d->root % 12u], col, 1);
            H->text(x, 150, 27, 0, d->kind == CH_NONE ? "" : KIND_NAME[d->kind % N_KINDS], col, 1);
        }
        H->text(4, 176, 232, 0, set.latch ? "LATCH: HOLD THE CHORD'S KEYS" : BACKING ? "REC: THE KEYS SET THE CHORD" : "FOLLOWING THE BASS PATTERN", set.latch ? C_ACC : C_GREY, 1);
        if (BACKING) { p = put_s(line, "SELECT CHORD  ALGO BARS: "); put_u(p, chord_bars()); }
        H->text(4, 200, 232, 0, AMBIENT ? "SELECT CHORD (2 BARS EACH)" : BACKING ? line : "SELECT LINK   REC LATCH", C_GREY, 1);
        break;
    }
    case PG_PARTS: {
        static const char *const K_PARTS[4] = {"WIND", "COLOUR", "FX BOX", "L.ECHO"};
        put_u(v[0], set.lvl_wind); put_u(v[1], set.wind_col); put_u(v[2], set.lvl_fx); put_u(v[3], set.ec_lead);
        bar[0] = set.lvl_wind; bar[1] = set.wind_col; bar[2] = set.lvl_fx; bar[3] = set.ec_lead;
        draw_knobs(K_PARTS, vals, bar, lit);
        p = put_s(line, "FX SPEED "); p = put_i(p, set.fx_speed); put_s(p, "  (SEL)");
        H->text(4, 136, 232, 0, line, C_WHITE, 0);
        /* (the small lines 14 apart: the host's text paints its own black line, and at 11 each cut the one above) */
        H->text(4, 156, 232, 0, "RISE FALL ARC SPARKLE", C_CREAM, 1);
        H->text(4, 170, 232, 0, "DROPS UP/DN METAL BUBBLE", C_CREAM, 1);
        H->text(4, 184, 232, 0, "F# GUST  BLACK ONE-SHOTS", C_CREAM, 1);
        p = put_s(line, "SEL BG: "); p = put_s(p, set.amb_arp ? set.phrase ? "RUN + " : "FX RUN" : "");
        put_s(p, set.phrase || !set.amb_arp ? PHRASE_NAME[set.phrase % (MD_BAND_PHRASES + 1u)] : "");
        H->text(4, 198, 232, 0, line, AMBIENT ? C_GREY : C_DIM, 1);
        p = put_s(line, "FX+K3/K4 PHASER L "); p = put_u(p, PH_LEAD); p = put_s(p, " BOX "); put_u(p, PH_BOX);
        H->text(4, 212, 232, 0, line, PH_LEAD || PH_BOX ? C_WHITE : C_GREY, 1);
        break;
    }
    case PG_FXSEQ: {
        if (fx_triplets()) {
            H->fill(0, 48, 240, 184, C_BLACK);
            H->text(4, 78, 232, 0, "TRIPLETS", C_CREAM, 0);
            H->text(4, 108, 232, 0, "PULSE FOLLOWS CHORD ROOT", C_GREY, 1);
            H->text(4, 128, 232, 0, "WITH OCTAVE ACCENTS", C_GREY, 1);
            H->text(4, 187, 232, 0, "ALGO PATTERN: TRIPLETS", C_CREAM, 0);
            H->text(4, 200, 232, 0, "PARTS: FX BOX LEVEL", C_GREY, 1);
            break;
        }
        static const char *const K_SEQ[4] = {"WHEN", "SOUND", "NOTE", "CHANCE"};
        static const uint16_t FX_COL[N_FX_SOUNDS] = {C_DIM, C_BLUE, C_WHITE, C_CREAM, C_ACC, C_GREY,
            HB_RGB(235, 70, 60), HB_RGB(150, 200, 255), HB_RGB(255, 240, 200), HB_RGB(120, 200, 110), HB_RGB(200, 120, 220),
            HB_RGB(110, 170, 170), HB_RGB(60, 150, 210), HB_RGB(160, 135, 90)};
        const md_band_fx_event_t *e = &set.fx[fx_cur % MD_BAND_FX_EVENTS];
        uint32_t span = FX_SPAN, at = e->at % span, key = fx_event_key(e->degree), now_bar = fx_bar();
        int now = fx_pattern_now();
        p = put_u(v[0], at / 8u + 1u); p = put_s(p, "."); put_u(p, at % 8u + 1u);
        put_s(v[1], FX_SOUND_NAME[e->sound % N_FX_SOUNDS]);
        p = put_s(v[2], NOTE_NAME[key % 12u]); put_u(p, key / 12u - 1u);
        put_u(v[3], e->chance);
        bar[0] = (uint8_t)(at * 100u / (span - 1u)); bar[1] = (uint8_t)(e->sound * 100u / (N_FX_SOUNDS - 1u));
        bar[2] = (uint8_t)(e->degree * 100u / (MD_BAND_FX_DEGREES - 1u)); bar[3] = e->chance;
        lit[0] = lit[2] = lit[3] = e->sound != 0;
        draw_knobs(K_SEQ, vals, bar, lit);
        /* the line: the bars (a longer tick every fourth), the bar playing, the cursor, then each event at its time,
         * higher for a higher note, in its sound's colour */
        H->fill(4, 166, 232, 1, C_GREY);
        for (k = 0; k <= span / 8u; k++)
            H->fill(4 + (int32_t)(k * 8u * 231u / span), k % 4u ? 163 : 158, 1, k % 4u ? 3 : 8, C_GREY);
        if (now_bar != 0xffu) H->fill(4 + (int32_t)(now_bar * 8u * 231u / span), 168, (int32_t)(8u * 231u / span), 3, C_ACC);
        H->fill(4 + (int32_t)(at * 231u / span), 130, 1, 36, e->sound ? C_ACC : C_GREY);
        for (k = 0; k < MD_BAND_FX_EVENTS; k++) {
            const md_band_fx_event_t *d = &set.fx[k];
            int32_t x = 4 + (int32_t)((d->at % span) * 231u / span), y = 160 - 2 * (int32_t)d->degree;
            if (!d->sound) continue;
            if (k == fx_cur) H->fill(x - 3, y - 2, 7, 8, C_ACC);
            H->fill(x - 1, d->how ? y - 4 : y, 3, d->how ? 8 : 4, FX_COL[d->sound % N_FX_SOUNDS]);   /* (a gesture: taller) */
        }
        p = put_s(line, "EVENT "); p = put_u(p, fx_cur + 1u); p = put_s(p, "/"); p = put_u(p, MD_BAND_FX_EVENTS);
        if (e->sound) { p = put_s(p, "  ARP: "); put_s(p, FX_HOW_NAME[e->how % MD_BAND_FX_HOWS]); }
        else put_s(p, "  FREE (SELECT)");
        H->text(4, 174, 232, 0, line, C_WHITE, 0);
        p = put_s(line, "ALGO PATTERN: "); put_s(p, now < 0 ? "YOURS" : FX_PATTERNS[now].name);
        H->text(4, 187, 232, 0, line, C_CREAM, 0);
        H->text(4, 200, 232, 0, set.lvl_fx ? "KEYS SET THE NOTE  SEL SOLO" : "FX BOX LEVEL IS 0 (PARTS)", C_GREY, 1);
        break;
    }
    case PG_STEPS: {
        if (BACKING) {                           /* a bass pattern: its notes named on the chord that plays (line_chord) */
            static const char *const K_LINE[4] = {"NOTE", "MARK", "GATE", "STEPS"}, *const MARK[4] = {"-", "TIE", "ACCENT", "BOTH"},
                *const ROLE_NAME[MD_BAND_ROLES] = {"REST", "ROOT", "3RD", "5TH", "7TH", "OCTAVE"};
            const uint8_t *q = PAT(LCUR);
            uint32_t len = PAT_LEN(LCUR), c = line_chord(), now = q[sq_step % len], role = now & MD_BAND_ROLE_MASK, playing = line_playing();
            uint32_t root = c < MD_BAND_BACKING_CHORDS ? set.chord[c].root : 0u, kind = c < MD_BAND_BACKING_CHORDS ? set.chord[c].kind : CH_NONE;
            uint32_t mark = (now & MD_BAND_ROLE_TIE ? 1u : 0u) + (now & MD_BAND_ROLE_ACCENT ? 2u : 0u);
            int key = md_band_bass_key(root, kind, now), iv = md_band_role_interval(kind, now);
            if (key >= 0) put_key(v[0], (uint32_t)key);
            else put_s(v[0], role ? "-" : "REST");
            put_s(v[1], MARK[mark]); put_u(v[2], LINE_GATE); put_u(v[3], len);
            if (iv >= 0 && (now & MD_BAND_ROLE_DOWN)) iv -= 12;
            bar[0] = (uint8_t)((iv < 0 ? 0 : iv) * 100 / 23); bar[1] = (uint8_t)(mark * 33u); bar[2] = LINE_GATE;
            bar[3] = len == 8u ? 33 : len == 12u ? 66 : 100;
            lit[0] = role != 0; lit[1] = role != 0 && mark != 0;
            draw_knobs(K_LINE, vals, bar, lit);
            for (k = 0; k < MD_BAND_BASS_STEPS; k++) {   /* sixteen sixteenths (the ones past an eight-step pattern's end
                                                  * dim); twelve triplets: two beats a row, their threes apart */
                int32_t x = len == 12u ? 4 + (int32_t)(k % 6u) * 29 + (k % 6u >= 3u ? 14 : 0) : 4 + (int32_t)(k % 8u) * 29;
                int32_t y = 131 + (int32_t)(k / (len == 12u ? 6u : 8u)) * 20;
                if (len == 12u && k >= 12u) break;
                uint32_t s8 = q[k], before = q[(k + len - 1u) % len];
                int at = md_band_bass_key(root, kind, s8), was = md_band_bass_key(root, kind, before);
                char t3[8];
                if (!(s8 & MD_BAND_ROLE_MASK)) put_s(t3, "-");
                else if (at < 0) put_s(t3, "?");                             /* (no chord to be a tone of) */
                else if ((s8 & MD_BAND_ROLE_TIE) && was == at && k < len) put_s(t3, "=");   /* held on */
                else put_key(t3, (uint32_t)at);
                H->text(x + 2, y + 3, 23, 0, t3, k >= len ? C_DIM : k == playing ? C_ACC : s8 & MD_BAND_ROLE_ACCENT ? C_CREAM : s8 & MD_BAND_ROLE_MASK ? C_WHITE : C_GREY, 1);
                box(x, y, k >= len ? C_BLACK : k == sq_step ? C_BLUE : k == playing ? C_ACC : C_DIM);
            }
            p = put_s(line, "STEP "); p = put_u(p, sq_step % len + 1u); p = put_s(p, ": ");
            if (!role) put_s(p, "REST");
            else if (c >= MD_BAND_BACKING_CHORDS) put_s(p, "NO CHORD SET");
            else if (now & MD_BAND_ROLE_DOWN) {    /* under the root */
                if (role >= MD_BAND_ROLE_SEMI) { p = put_s(p, "-"); p = put_u(p, 12u - (role - MD_BAND_ROLE_SEMI) % 12u); }
                else p = put_s(p, role == MD_BAND_ROLE_ROOT ? "OCTAVE" : ROLE_NAME[role % MD_BAND_ROLES]);
                p = put_s(p, " UNDER "); p = put_s(p, NOTE_NAME[root % 12u]); p = put_s(p, " "); put_s(p, KIND_NAME[kind % N_KINDS]);
            } else {
                if (role >= MD_BAND_ROLE_SEMI) { p = put_s(p, "+"); p = put_u(p, role - MD_BAND_ROLE_SEMI); p = put_s(p, " OVER "); }
                else { p = put_s(p, ROLE_NAME[role % MD_BAND_ROLES]); p = put_s(p, " OF "); }
                p = put_s(p, NOTE_NAME[root % 12u]); p = put_s(p, " "); put_s(p, KIND_NAME[kind % N_KINDS]);
            }
            H->text(4, 174, 232, 0, line, C_WHITE, 1);
            H->text(4, 190, 232, 0, line_rec ? running ? "REC: PLAY IT IN" : "REC: PRESS PLAY" : "KEYS A NOTE   ARP A REST", line_rec ? C_ACC : C_CREAM, 1);
            H->text(4, 206, 232, 0, LCUR ? "ALGO A-D  OCT- UNDO  + COPY A" : "ALGO A-D  OCT- UNDO  + COPY B", C_GREY, 1);
            H->text(4, 220, 232, 0, "A KEY HELD + ARP: HELD ON", C_GREY, 1);
            break;
        }
        static const char *const K_STEPS[4] = {"NOTE", "TIE", "STEP", "SONG"}, *const DIV_NAME[3] = {"1/16", "1/8", "1/4"};
        const uint8_t *q = sq.step[sq_cur % MD_BAND_SEQS];
        uint32_t now = q[sq_step % MD_BAND_SEQ_STEPS], d = sq.div[sq_cur % MD_BAND_SEQS] % 3u, playing = seq_playing(0);
        if (now & 127u) put_key(v[0], now & 127u);
        else put_s(v[0], "REST");
        put_s(v[1], now & MD_BAND_SEQ_TIE ? "ON" : "OFF"); put_s(v[2], DIV_NAME[d]); put_s(v[3], sq.on ? "ON" : "OFF");
        bar[0] = (uint8_t)((now & 127u) * 100u / 127u); bar[1] = now & MD_BAND_SEQ_TIE ? 100 : 0; bar[2] = (uint8_t)(d * 50u); bar[3] = sq.on ? 100 : 0;
        lit[0] = lit[1] = (now & 127u) != 0; lit[3] = sq.on;
        draw_knobs(K_STEPS, vals, bar, lit);
        for (k = 0; k < MD_BAND_SEQ_STEPS; k++) {   /* the sixteen steps, two rows: the cursor's box, the one playing */
            int32_t x = 4 + (int32_t)(k % 8u) * 29, y = 131 + (int32_t)(k / 8u) * 20;
            uint32_t s8 = q[k], before = q[(k + MD_BAND_SEQ_STEPS - 1u) % MD_BAND_SEQ_STEPS];
            char t3[8];
            if (!(s8 & 127u)) put_s(t3, "-");
            else if ((s8 & MD_BAND_SEQ_TIE) && (before & 127u) == (s8 & 127u)) put_s(t3, "=");   /* held on */
            else put_key(t3, s8 & 127u);
            H->text(x + 2, y + 3, 23, 0, t3, k == playing ? C_ACC : s8 & 127u ? C_WHITE : C_GREY, 1);
            box(x, y, k == sq_step ? C_BLUE : k == playing ? C_ACC : C_DIM);
        }
        p = put_s(line, "SEQUENCE "); *p++ = (char)('A' + sq_cur % MD_BAND_SEQS); p = put_s(p, "   STEP "); put_u(p, sq_step + 1u);
        H->text(4, 174, 232, 0, line, C_WHITE, 1);
        H->text(4, 190, 232, 0, "KEYS A NOTE   ARP A REST", C_CREAM, 1);
        H->text(4, 206, 232, 0, "ALGO A-D   SELECT THE STEP", C_GREY, 1);
        break;
    }
    case PG_SONG: {
        if (BACKING) {
            static const char *const K_SEC[4] = {"ENERGY", "ENTRY", "PLAYS", "TIMES"}, *const LAYER[4] = {"STRINGS", "BASS", "DRUMS", "AIR"};
            sec_t e = sec_of(sec_cur);
            const uint8_t o = *order_at(ord_cur);
            uint32_t slot = ORDER_SLOTS, n = 0;
            if (running && ORDER_ON && !order_hold) (void)order_at_bar(snap.position.quarter / 4u, &slot);
            while (n < ORDER_SLOTS && (*order_at(n) & 0x80u)) n++;
            put_i(v[0], e.energy); put_u(v[1], ord_cur + 1u);
            put_s(v[2], o & 0x80u ? SECTION_NAME[o & 3u] : "-");
            if (o & 0x80u) put_u(v[3], (o >> 2 & 15u) + 1u); else put_s(v[3], "-");
            bar[0] = (uint8_t)((e.energy + 60) * 100 / 120); bar[1] = (uint8_t)(ord_cur * 100u / (ORDER_SLOTS - 1u));
            bar[2] = o & 0x80u ? (uint8_t)(((o & 3u) + 1u) * 25u) : 0; bar[3] = o & 0x80u ? (uint8_t)(((o >> 2 & 15u) + 1u) * 100u / 16u) : 0;
            lit[0] = e.energy != 0; lit[2] = lit[3] = (o & 0x80u) != 0;
            draw_knobs(K_SEC, vals, bar, lit);
            for (k = 0; k < N_SECTIONS; k++) {   /* the four: the cursor's in blue, the one playing orange */
                int32_t x = 4 + (int32_t)k * 59;
                H->fill(x, 130, 56, 18, k == sec_cur ? C_BLUE : C_DIM);
                H->fill(x + 2, 132, 52, 14, C_BLACK);
                H->text(x, 131, 56, 0, SECTION_NAME[k], k == section ? C_ACC : sec_of(k).own ? C_WHITE : C_GREY, 1);
            }
            for (k = 0; k < 4u; k++) H->text(4 + (int32_t)k * 59, 150, 56, 0, LAYER[k], e.off >> k & 1u ? C_DIM : C_WHITE, 1);
            p = put_s(line, "BASS "); p = put_s(p, e.bass_b ? "B" : "A"); p = put_s(p, e.hold ? "  HOLD" : "  MOVE");
            p = put_s(p, "  TAMB "); put_s(p, e.extras & X_TAMBOURINE ? "ON" : "OFF");
            H->text(4, 166, 232, 0, line, C_CREAM, 1);
            for (k = 0; k < ORDER_SLOTS; k++) {  /* the order: I M L O and how many times; past its end grey */
                int32_t x = 4 + (int32_t)k * 29;
                uint8_t oo = *order_at(k);
                char t3[6];
                if (k < n) { t3[0] = SECTION_NAME[oo & 3u][0]; put_u(t3 + 1, (oo >> 2 & 15u) + 1u); } else put_s(t3, "-");
                H->text(x + 2, 185, 23, 0, t3, k == slot ? C_ACC : k < n && (ARR_MORE & 0x80u) ? C_WHITE : C_GREY, 1);
                box(x, 182, k == ord_cur ? C_BLUE : k == slot ? C_ACC : C_DIM);
            }
            H->text(4, 204, 232, 0, ARR_MORE & 0x80u ? "ALGO ORDER: ON   SEL FACTORY" : "ALGO ORDER: OFF  SEL FACTORY", ARR_MORE & 0x80u ? C_ACC : C_GREY, 1);
            H->text(4, 220, 232, 0, "KEYS: 4 LAYERS,BASS,HOLD,TAMB", C_GREY, 1);
            break;
        }
        static const char *const K_SONG[4] = {"SEQ", "", "", "SONG"};
        uint32_t slot = 0, n = 0, bars = 0, now = sq.song[sq_slot % MD_BAND_SONG_SLOTS];
        (void)seq_playing(&slot);
        while (n < MD_BAND_SONG_SLOTS && sq.song[n] >= 1u && sq.song[n] <= MD_BAND_SEQS) bars += md_band_seq_bars(sq.div[sq.song[n++] - 1u]);
        if (now) { v[0][0] = (char)('A' + now - 1u); v[0][1] = 0; } else put_s(v[0], "END");
        v[1][0] = v[2][0] = 0; put_s(v[3], sq.on ? "ON" : "OFF");
        bar[0] = (uint8_t)(now * 25u); bar[3] = sq.on ? 100 : 0; lit[1] = lit[2] = 0; lit[3] = sq.on;
        draw_knobs(K_SONG, vals, bar, lit);
        for (k = 0; k < MD_BAND_SONG_SLOTS; k++) {   /* the slots: what is past the end is grey */
            int32_t x = 4 + (int32_t)(k % 8u) * 29, y = 131 + (int32_t)(k / 8u) * 20;
            char t3[4] = {0, 0, 0, 0};
            t3[0] = sq.song[k] ? (char)('A' + sq.song[k] - 1u) : '-';
            H->text(x + 2, y + 3, 23, 0, t3, k == slot ? C_ACC : k < n ? C_WHITE : C_GREY, 1);
            box(x, y, k == sq_slot ? C_BLUE : k == slot ? C_ACC : C_DIM);
        }
        p = put_s(line, "SLOT "); p = put_u(p, sq_slot + 1u); p = put_s(p, "   THE SONG: "); p = put_u(p, bars); put_s(p, bars == 1u ? " BAR" : " BARS");
        H->text(4, 174, 232, 0, line, C_WHITE, 1);
        H->text(4, 190, 232, 0, "SELECT A SLOT   KNOB1 A-D", C_CREAM, 1);
        H->text(4, 206, 232, 0, "THE FIRST - IS ITS END", C_GREY, 1);
        break;
    }
    case PG_PLAY: {
        static const char *const K_PLAY[4] = {"INTENS", "MOVE", "BRIGHT", "SPACE"}, *const LAYER[4] = {"STRINGS", "BASS", "DRUMS", "AIR"};
        static const uint8_t OF[4] = {M_INTENSITY, 0, M_BRIGHT, M_SPACE};   /* the knob's macro (the second: set.motion) */
        uint32_t loop = chain.total_bars ? chain.total_bars : 1u;
        for (k = 0; k < 4u; k++) {
            if (k == 1u) { put_u(v[1], set.motion); bar[1] = set.motion; lit[1] = set.motion != 0; continue; }
            put_i(v[k], sq.macro[OF[k]]); bar[k] = (uint8_t)(50 + sq.macro[OF[k]]); lit[k] = sq.macro[OF[k]] != 0;
        }
        draw_knobs(K_PLAY, vals, bar, lit);
        /* what plays, and after " > " what waits for the bar line (asked for, or already on its way to it) */
        uint32_t now = section_from != 0xffu ? section_from : section;
        uint32_t next = section_next != 0xffu ? section_next : section_from != 0xffu ? section : 0xffu;
        p = put_s(line, SECTION_NAME[now % N_SECTIONS]);
        if (next != 0xffu && next != now) { p = put_s(p, " > "); put_s(p, SECTION_NAME[next % N_SECTIONS]); }
        H->text(4, 136, 232, 0, line, next != 0xffu && next != now ? C_ACC : C_WHITE, 0);
        p = put_s(line, "KEY "); p = key_name(p, -key_from);
        if (key_next || key_from) { p = put_s(p, " > "); key_name(p, key_next); }
        H->text(4, 158, 170, 0, line, key_next || key_from ? C_ACC : C_CREAM, 0);
        if (running) { p = put_u(line, (snap.position.quarter / 4u) % loop + 1u); p = put_s(p, "."); put_u(p, snap.position.quarter % 4u + 1u); }
        else put_s(line, "-.-");
        H->text(176, 158, 60, 0, line, running ? C_WHITE : C_GREY, 2);
        for (k = 0; k < 4u; k++) H->text(4 + (int32_t)k * 59, 182, 56, 0, LAYER[k], sec_of(now).off >> k & 1u ? C_DIM : C_WHITE, 1);
        H->text(4, 198, 232, 0, smk ? "K2 FILTER K3 RESO K4 LEAD" : "SELECT SECTION   ALGO KEY", C_GREY, 1);
        H->text(4, 212, 232, 0, "SEL: THE KNOBS AS THE SETUP", C_GREY, 1);
        break;
    }
    case PG_MIX:
        for (k = 0; k < 4u; k++) { put_u(v[k], set.lvl[k]); bar[k] = set.lvl[k]; lit[k] = set.lvl[k] != 0; }
        draw_knobs(K_MIX, vals, bar, lit);
        p = put_s(line, "REVERB "); p = put_u(p, set.reverb); p = put_s(p, "%  MOTION "); p = put_u(p, set.motion);
        put_s(p, "%");
        H->text(4, 136, 232, 0, line, C_WHITE, 0);
        p = put_s(line, "SETUP "); p = put_u(p, set.setup + 1u); p = put_s(p, " "); p = put_s(p, SETUP_NAME);
        put_s(p, AMBIENT ? "  AMB" : BACKING ? "  BACK" : "  BAND");
        H->text(4, 158, 232, 0, line, C_CREAM, 0);
        H->text(4, 180, 232, 0, "ALGO REVERB  SELECT MOTION", C_GREY, 1);
        if (snap.meters.clipped) H->text(4, 191, 232, 0, "CLIPPING: LOWER THE LEVELS", C_ACC, 1);
        H->text(4, 200, 232, 0, "FX AGAIN: FX BOX, LEAD", C_GREY, 1);
        break;
    default:
        put_u(v[0], set.ec_fb); put_u(v[1], set.ec_tone); put_u(v[2], set.ec_str); put_u(v[3], set.ec_lead);
        bar[0] = set.ec_fb; bar[1] = set.ec_tone; bar[2] = set.ec_str; bar[3] = set.ec_lead; lit[2] = set.ec_str != 0; lit[3] = set.ec_lead != 0;
        draw_knobs(K_ECHO, vals, bar, lit);
        p = put_s(line, "TIME "); p = put_s(p, EC_DIV_NAME[set.ec_div % 7u]); put_s(p, "   (ALGORITHM)");
        H->text(4, 136, 232, 0, line, set.ec_div ? C_WHITE : C_GREY, 0);
        p = put_s(line, "HALL "); p = put_s(p, HALLS[set.hall % N_HALLS].name); put_s(p, "   (SELECT)");
        H->text(4, 158, 232, 0, line, C_CREAM, 0);
        H->text(4, 180, 232, 0, "SENDS: BASS AND DRUMS DRY", C_GREY, 1);
        H->text(4, 200, 232, 0, "FX AGAIN: THE MIX", C_GREY, 1);
        break;
    }
    if (set.page == PG_LEAD || set.page == PG_MIX)
        H->text(4, 220, 232, 0, smk ? "HOLD FX + K5: MIX FILTER" : "HOLD FX + KNOB1: MIX FILTER", C_ACC, 1);
}
static uint32_t playing_chord(void)              /* the chord sounding: AMBIENT's eight two-bar chords, BAND's link */
{
    if (!running) return 0xffu;
    return AMBIENT ? (snap.position.quarter / 8u) % 8u : BACKING ? chord_now() : cur_link;
}
/* The effect sequence's gestures: an event whose HOW is not ONCE is played here, when the sequence comes to its
 * eighth (the pattern holds only the single hits): several hits of its sound from its note, through the setup's
 * pentatonic in AMBIENT (in key whatever the chord, as the single hits) and through the pentatonic of the link's own
 * chord in BAND (its links change key). How many and how fast is the sound's: a struck one runs two octaves in
 * sixteenths (an ARC twenty-four to the bar, to be back within it), a long one is a few, well apart. One gesture at a
 * time: the next takes over. */
static const struct { uint8_t n, every, sixteenths; } FX_GESTURE[MD_FX_RECIPES] = {   /* hits, scale steps apart, time apart */
    {11, 1, 1}, {11, 1, 1}, {11, 1, 1}, {11, 1, 1}, {11, 1, 1},   /* DROP PING BUBBLE CHIRP METAL */
    {6, 2, 2}, {3, 2, 8}, {4, 1, 4}, {3, 2, 8}, {3, 2, 6},        /* ZAP WHISTLE GULL TWITTER BLEEPS */
    {3, 2, 8}, {2, 3, 16}, {2, 2, 12}};                          /* WHOOSH SURF THUNDER */
static void fx_gesture(const md_band_fx_event_t *e)
{
    run_t *r = &runs[2];
    uint32_t recipe = (e->sound - 1u) % MD_FX_RECIPES, n = 0, k, shape, link = playing_chord();
    const uint8_t every = FX_GESTURE[recipe].every, want = FX_GESTURE[recipe].n;
    uint8_t up[RUN_MAX];
    if (AMBIENT || link >= ARP_CHAIN || set.chord[link].kind == CH_NONE || set.chord[link].kind >= N_KINDS) {
        for (k = 0; k < want; k++) {             /* the scale goes on over the sequence's three octaves */
            uint32_t d = e->degree + k * every, key = fx_event_key(d % MD_BAND_FX_DEGREES) + 36u * (d / MD_BAND_FX_DEGREES);
            if (key > 120u) break;
            up[n++] = (uint8_t)key;
        }
    } else {
        uint32_t root, note = fx_event_key(e->degree), pcs = run_scale(note, 0, &root), m, seen = 0;
        for (m = note; m <= 120u && n < want; m++)
            if (pcs >> ((m + 12u - root) % 12u) & 1u) { if (!(seen++ % every)) up[n++] = (uint8_t)m; }
    }
    shape = e->how == MD_BAND_FX_DOWN ? SH_DOWN : e->how == MD_BAND_FX_ARC ? SH_ARC : e->how == MD_BAND_FX_SPARKLE ? SH_SPARKLE : SH_UP;
    run_shape(r, up, n, shape);
    r->track = T_FX;
    r->recipe = (uint8_t)recipe;
    r->held = (uint8_t)shape;
    r->sync = 1;
    r->i = 0;
    r->vel = (uint8_t)md_band_fx_velocity(e->sound);
    r->step = FX_GESTURE[recipe].sixteenths == 1u && shape == SH_ARC ? 10000u / set.tempo
                                                                    : 15000u * FX_GESTURE[recipe].sixteenths / set.tempo;
    r->next = H->ms();
}
static void fx_gestures(void)                    /* main loop: the gesture on the eighth the sequence has come to */
{
    static uint32_t last = 0xffffffffu;
    uint32_t span = FX_SPAN, now, k;
    if (!running) {
        if (last != 0xffffffffu) runs[2].n = 0;  /* stopped: the gesture with it (one tried on FX SEQ plays on) */
        last = 0xffffffffu;
        return;
    }
    now = (snap.position.quarter % (span / 2u)) * 2u + snap.position.unit / 4800u;
    if (now == last) return;
    last = now;
    if (SEC.off & MD_BAND_LAYER_AIR) return;    /* the section plays without the box */
    for (k = 0; k < MD_BAND_FX_EVENTS; k++) {
        const md_band_fx_event_t *e = &set.fx[k];
        if (!e->sound || !e->how || !e->chance || e->at % span != now) continue;
        run_rng = run_rng * 1664525u + 1013904223u;
        if ((run_rng >> 16) % 100u < e->chance) fx_gesture(e);
        break;                                   /* (the first in the list has the eighth) */
    }
}
static uint32_t seq_hash(void)                   /* STEPS and SONG: the sequences, the cursors, what plays */
{
    const uint8_t *b = (const uint8_t *)&sq;
    uint32_t i, h = 0, slot = 0, step;
    if (set.page != PG_STEPS && set.page != PG_SONG) return (uint32_t)sq.on * 40503u + (BACKING ? ARR_FLAGS * 7u : 0u);
    if (BACKING && set.page == PG_SONG && running && ORDER_ON) (void)order_at_bar(snap.position.quarter / 4u, &slot);
    for (i = 0; i < sizeof sq; i++) h = (h ^ b[i]) * 16777619u;
    step = BACKING ? line_playing() + 32u * line_chord() + 4096u * line_rec : seq_playing(&slot);
    return h + sq_cur * 101u + sq_step * 1009u + sq_slot * 10007u + step * 3u + slot * 5u + sec_cur * 17u + ord_cur * 19u + order_hold * 23u;
}
static uint32_t state_hash(void)
{
    const uint8_t *b = (const uint8_t *)&set;
    uint32_t i, h = 2166136261u;
    for (i = 0; i < sizeof set; i++) h = (h ^ b[i]) * 16777619u;
    return (h ^ (cur_link + 1u) << 24 ^ playing_chord() << 16 ^ running << 23 ^ (snap.meters.clipped != 0) << 22 ^ room_forced << 21)
           + solo_track * 7919u + (uint32_t)sweep_cut * 31u + (uint32_t)sweep_res * 131u
           + (set.page == PG_FXSEQ ? fx_cur * 977u + fx_bar() * 613u : 0u) + seq_hash()
           + section * 389u + section_next * 53u + (uint32_t)(key_next + 12) * 59u + section_from * 4099u + (uint32_t)(key_from + 12) * 8209u
           + (uint8_t)sq.macro[0] * 3u + (uint8_t)sq.macro[1] * 769u + (uint8_t)sq.macro[2] * 196613u
           + (set.page == PG_PLAY && running ? (snap.position.quarter + 1u) * 7u : 0u) + unsaved() * 1223u;
}
static void draw_banner(void)                   /* the setup just chosen, over the page */
{
    char t[24], *p;
    H->fill(8, 60, 224, 150, C_ACC);
    H->fill(11, 63, 218, 144, C_BLACK);
    p = put_s(t, "SETUP "); p = put_u(p, set.setup + 1u); p = put_s(p, " OF "); put_u(p, N_SETUPS);
    H->text(16, 72, 208, 0, t, C_GREY, 1);
    H->text(16, 96, 208, 0, SETUP_NAME, C_ACC, 0);
    H->text(16, 130, 208, 0, SETUPS[set.setup % N_SETUPS].about, C_CREAM, 1);
    H->text(16, 150, 208, 0, AMBIENT ? "AMBIENT: PLAY TO START" : BACKING ? "BACKING: PLAY, THEN SOLO" : "BAND: PLAY TO START", C_WHITE, 1);
    H->text(16, 180, 208, 0, "PRESETS: ANOTHER SETUP", C_GREY, 1);
}
/* The lamps, so the panel says what it does (the dock's way: lit is what is on, a glow what could be pressed):
 *   EDIT GLO ENV LFO SEQ FX   the page's own button lit, the others a glow
 *   PLAY                      lit while the band runs (off for the first half of each beat while a section or a key
 *                             waits for the bar line), a glow when it is stopped
 *   REC                       lit: the latch; SEL lit: a part is heard alone; else a glow where the page gives it a use
 *   OCT- OCT+                 a glow while there is an octave to go to; on DRUMS the lever: A or B lit
 *   SAVE ARP                  a glow
 *   the keys                  a glow where they play, lit while held; on DRUMS the rhythm's keys lit, the other
 *                             rhythm keys and the three extras a glow
 * Sent when one changes, and all of them again once a second and when the host asks for the whole screen (a host
 * that had the lamps while the module was away gives no other sign). HOME is the host's. */
static uint8_t page_part(void);
static void leds(uint32_t full)
{
    enum { N_LAMPS = 14u + 27u };
    static uint8_t sent[N_LAMPS];
    static uint32_t all_at;
    uint8_t want[N_LAMPS];
    uint32_t k, waits = section_next != 0xffu || key_next || section_from != 0xffu || key_from;
    uint32_t fx_page = set.page == PG_MIX || set.page == PG_ECHO || set.page == PG_PARTS || set.page == PG_FXSEQ;
    if (H->ms() - all_at > 1000u) { full = 1; all_at = H->ms(); }
    for (k = 0; k < N_LAMPS; k++) want[k] = 0;
    want[HB_BTN_EDIT] = set.page == PG_STRINGS ? 1 : 2;
    want[HB_BTN_GLO] = set.page == PG_LEAD || set.page == PG_PLAY ? 1 : 2;
    want[HB_BTN_ENV] = set.page == PG_BASS ? 1 : 2;
    want[HB_BTN_LFO] = set.page == PG_DRUMS ? 1 : 2;
    want[HB_BTN_SEQ] = set.page == PG_CHORDS || set.page == PG_STEPS || set.page == PG_SONG ? 1 : 2;
    want[HB_BTN_FX] = fx_page ? 1 : 2;
    want[HB_BTN_PLAY] = !running ? 2 : waits && snap.position.unit < MD_UNITS_PER_QUARTER / 2u ? 0 : 1;
    want[HB_BTN_REC] = set.page == PG_STEPS && BACKING ? (line_rec ? 1 : 2) : set.latch ? 1 : 2;
    want[HB_BTN_SEL] = solo_track != 0xffu ? 1 : page_part() != 0xffu || set.page == PG_PARTS || set.page == PG_PLAY ? 2 : 0;
    want[HB_BTN_SAVE] = want[HB_BTN_ARP] = 2;
    if (set.page == PG_DRUMS) { want[HB_BTN_OCT_DOWN] = set.rh_section ? 2 : 1; want[HB_BTN_OCT_UP] = set.rh_section ? 1 : 2; }
    else if (BACKING && (set.page == PG_STEPS || set.page == PG_SONG)) { want[HB_BTN_OCT_DOWN] = undo_has ? 2 : 0; want[HB_BTN_OCT_UP] = set.page == PG_STEPS ? 2 : 0; }
    else { want[HB_BTN_OCT_DOWN] = set.oct > 0 ? 2 : 0; want[HB_BTN_OCT_UP] = set.oct < 6u ? 2 : 0; }
    for (k = 0; k < 27u; k++) {
        uint8_t v;
        if (set.page != PG_DRUMS) v = key_token[k] ? 1 : 2;
        else if (k > 17u) v = 0;
        else if (WHITE[k] >= 0) v = set.rh_keys >> WHITE[k] & 1u ? 1 : 2;
        else if (k >= 8u) v = set.rh_xmask >> (3u + (k == 8u ? 0u : k == 10u ? 1u : k == 13u ? 2u : k == 15u ? 3u : 4u)) & 1u ? 2 : 1;   /* a part: lit while it plays */
        else v = k == 1u ? (set.rh_xmask & 1u ? 1 : 2) : k == 3u ? (set.rh_xmask & 2u ? 1 : 2) : k == 5u ? (set.rh_xmask & 4u ? 1 : 2) : 0;
        want[HB_LED_KEY(k)] = v;
    }
    for (k = 0; k < N_LAMPS; k++) {
        if (k == HB_BTN_HOME || (!full && sent[k] == want[k])) continue;
        H->led(k, want[k]);
        sent[k] = want[k];
    }
    if (smk) {   /* KNOB BANK lit: the PLAY page; FADER BANK lit: the faders are its knobs; < > a glow where a section is */
        static uint8_t xsent[4];
        uint32_t at = section_next != 0xffu ? section_next : section;
        uint8_t x[4] = {set.page == PG_PLAY ? 1 : 2, fader_bank ? 1 : 2, at > 0u ? 2 : 0, at + 1u < N_SECTIONS ? 2 : 0};
        for (k = 0; k < 4u; k++) {
            if (!full && xsent[k] == x[k]) continue;
            H->led(HB_LED_XBTN(HB_BTN_KNOB_BANK + k), x[k]);
            xsent[k] = x[k];
        }
#ifdef HB_LED_PAD
        static uint8_t pad_beat = 4;
        uint8_t beat = running ? (uint8_t)(snap.position.quarter % 4u) : 4u;
        if (full || beat != pad_beat) {
            for (k = 0; k < 4u; k++) H->led(HB_LED_PAD(k), k == beat ? (k == 0 ? 1u : 2u) : 0u);
            pad_beat = beat;
        }
#endif
    }
}
static void draw(uint32_t full)
{
    if (!md_session_snapshot(&S, &snap)) running = snap.running;
#ifdef MD_STRESS_HOOK
    MD_STRESS_HOOK(2, 0);                        /* tests/stress only: timed events of a long run */
#endif
    (void)md_session_pending(&S);               /* takes up acknowledged edits */
    schedule_links();
    arrange();
    pump();
    if (restart && !todo && !running) { band(1); restart = 0; }
    if (!todo) motion();
    wind_sweep();
    chords_follow();
    fx_gestures();
    run_tick();
    if (banner_on && H->ms() - banner_t > 2000u) { banner_on = 0; banner_shown = 0xffu; drawn_page = ~0u; }
    /* The SMK-37 services input in the host loop that also waits for LCD transfers.
     * Leave the last screen up during a take and repaint once the backing stops. */
    uint32_t defer_lcd = smk && (running || restart);
    if (defer_lcd) drawn_page = ~0u;
    else {
        uint32_t h = state_hash();
        if (full || set.page != drawn_page) { H->fill(0, 0, 240, 240, C_BLACK); drawn_page = set.page; drawn = ~0u; banner_shown = 0xffu; }
        if (h != drawn) { draw_head(); if (!banner_on) draw_body(full); drawn = h; }
        if (banner_on && banner_shown != set.setup) { draw_banner(); banner_shown = set.setup; }
    }
    leds(full);
    if (dirty && !scene_preview && !defer_lcd && H->ms() - t_save > 2000u) {
        record_save();
        dirty = 0;
    }
}

/* ---- the panel */
static void page_to(uint32_t pg) { set.page = (uint8_t)pg; touch(); }
/* LATCH: the chord under the cursor from the keys held. One key is its root. More: each held key is tried as the
 * root, the lowest first, and the chord is the first kind whose notes are exactly the ones held (a seventh or a ninth
 * also without its fifth); held keys that make no chord the module has leave the kind and set the lowest as root. */
static void chord_from_keys(chord_t *c, uint32_t note)
{
    static const struct { uint16_t pcs; uint8_t kind; } SHAPE[] = {
        {0x089, CH_MIN}, {0x091, CH_MAJ}, {0x489, CH_MIN7}, {0x409, CH_MIN7}, {0x891, CH_MAJ7}, {0x811, CH_MAJ7},
        {0x085, CH_SUS2}, {0x0a1, CH_SUS4}, {0x081, CH_5TH}, {0x40d, CH_MIN9}, {0x48d, CH_MIN9}, {0x095, CH_ADD9}};
    uint32_t k, j, i, n = 0, low = 27;
    for (k = 0; k < 27u; k++) if (latch_keys >> k & 1u) { n++; if (low == 27u) low = k; }
    if (n < 2u) { c->root = (uint8_t)(note % 12u); if (c->kind == CH_NONE) c->kind = CH_MIN; return; }
    for (k = low; k < 27u; k++) {
        uint32_t pcs = 0;
        if (!(latch_keys >> k & 1u)) continue;
        for (j = 0; j < 27u; j++) if (latch_keys >> j & 1u) pcs |= 1u << ((j + 120u - k) % 12u);
        for (i = 0; i < sizeof SHAPE / sizeof SHAPE[0]; i++)
            if (SHAPE[i].pcs == pcs) { c->root = (uint8_t)((29u + k) % 12u); c->kind = SHAPE[i].kind; return; }
    }
    c->root = (uint8_t)((29u + low) % 12u);
    if (c->kind == CH_NONE) c->kind = CH_MIN;
}
/* the note the first key plays, for the host: an SMK-37's outer keys then go on from the module's octave, not the
 * host's own */
static void octave_tell(void) { if (HB_HOST_HAS(H, key_base) && H->key_base) H->key_base(29u + 12u * set.oct); }

static void lead_on(uint8_t note, uint8_t vel, md_source_id_t source, md_note_token_t *slot)
{
    if (set.run) { if (*slot) (void)md_session_note_off(&S, T_LEAD, source, *slot); run_start(note, vel, source, slot); return; }
    if (*slot) (void)md_session_note_off(&S, T_LEAD, source, *slot);   /* a repeated key-down: the old one first */
    *slot = 0;
    (void)md_session_note_on(&S, T_LEAD, source, note, vel ? vel : 100, 0, slot);
}
/* the part a page's keys play and SEL solos: strings, bass and lead pages their own part, DRUMS the drums */
static uint8_t page_part(void)
{
    switch (set.page) {
    case PG_STRINGS: case PG_CHORDS: return T_STRINGS;
    case PG_BASS: return T_BASS;
    case PG_DRUMS: return T_DRUMS;
    case PG_LEAD: return T_LEAD;
    case PG_FXSEQ: return T_FX;
    case PG_STEPS: return BACKING ? T_BASS : T_LEAD;   /* (a backing's STEPS: its bass) */
    case PG_SONG: return BACKING ? 0xffu : T_LEAD;
    default: return 0xffu;
    }
}
static void solo_toggle(void)
{
    uint8_t part = page_part();
    if (part == 0xffu) return;
    if (solo_track != 0xffu) (void)command(MD_CMD_SOLO, solo_track, 0, 0);
    if (solo_track == part) { solo_track = 0xffu; return; }   /* the same part again: everyone back */
    if (!command(MD_CMD_SOLO, part, 0, 1)) solo_track = part;
}
static void sweep_send(void)                     /* the master filter: in only while it does something */
{
    int on = sweep_cut < 990 || sweep_res > 0;
    (void)param(T_STRINGS, MD_TARGET_MASTER_FILTER | MD_FILTER_CUTOFF, sweep_cut);
    (void)param(T_STRINGS, MD_TARGET_MASTER_FILTER | MD_FILTER_RESONANCE, sweep_res);
    (void)command(MD_CMD_BYPASS, MD_BYPASS_MASTER, 0, on ? 0u : 1u);
}
static void lead_off(md_source_id_t source, md_note_token_t *slot)
{
    run_key_up(slot);
    if (*slot) (void)md_session_note_off(&S, T_LEAD, source, *slot);   /* a refused off becomes a source flush */
    *slot = 0;
}
/* PARTS: the keys play the effects box. The white keys from the lowest F, round again an octave up: gestures through
 * the chord's pentatonic, two octaves from the key: RISE, FALL, ARC (up and back) and SPARKLE on glass pings, DROPS
 * UP and DROPS DOWN, METAL FALL, BUBBLE RISE. The first F# the wind gust while held; the other black keys one hit each,
 * DROP PING BUBBLE CHIRP METAL ZAP WHISTLE GULL TWITTER BLEEPS WHOOSH SURF THUNDER round, at the key's pitch (the three
 * of noise: its colour). The long ones play at twice the strength the sequence gives them: by hand they are in front. */
static const struct { const char *name; uint8_t recipe, shape, step; } FX_RUN[8] = {
    {"RISE", MD_FX_PING, SH_UP, 55}, {"FALL", MD_FX_PING, SH_DOWN, 55}, {"ARC", MD_FX_PING, SH_ARC, 50},
    {"SPARKLE", MD_FX_PING, SH_SPARKLE, 75}, {"DROPS UP", MD_FX_DROP, SH_UP, 60}, {"DROPS DOWN", MD_FX_DROP, SH_DOWN, 60},
    {"METAL FALL", MD_FX_METAL, SH_DOWN, 85}, {"BUBBLE RISE", MD_FX_BUBBLE, SH_UP, 70}};
static void fx_key(uint32_t k, uint32_t note, int32_t vel)
{
    static const uint16_t BLACK = 0x54au;        /* the pitch classes C# D# F# G# A# (bits) */
    uint32_t j, count = 0, v = vel > 0 && vel < 128 ? (uint32_t)vel : 100u;
    int black = BLACK >> ((5u + k) % 12u) & 1u;  /* (key 0 is an F) */
    if (k == 1u) { gust_key = 1; wind_gust = 1; return; }
    for (j = 0; j < k; j++) count += (uint32_t)((BLACK >> ((5u + j) % 12u) & 1u) == (uint32_t)black);
    if (black) {                                 /* (the gust is the first black) */
        uint32_t recipe = (count - 1u) % MD_FX_RECIPES;
        if (recipe > MD_FX_METAL) { v = v * 2u * md_band_fx_velocity(recipe + 1u) / 100u; v = v > 127u ? 127u : v ? v : 1u; }
        fx_hit(recipe, note, v);
        return;
    }
    {
        run_t *r = &runs[1];
        uint32_t root, pcs = run_scale(note, 0, &root), e = count % 8u;
        run_stop(r);
        r->track = T_FX;
        r->recipe = FX_RUN[e].recipe;
        r->held = FX_RUN[e].shape;               /* (an effects run holds nothing: the field keeps its shape) */
        run_fill(r, note, pcs, root, FX_RUN[e].shape);
        r->i = 0;
        r->vel = (uint8_t)v;
        r->step = FX_RUN[e].step;
        r->next = H->ms();
    }
}
static void key_down(uint32_t k, int32_t vel)
{
    uint32_t note = 29u + k + 12u * set.oct;     /* octave 0: the lowest key F1, 6: F7 */
    if (k >= 27u) return;
    if (set.page == PG_DRUMS) {                 /* the rhythm keys */
        /* a key by itself is its rhythm (the lit one again: none). With another rhythm key held down, the two play
         * together, and more the same way: their hits on the one machine's voices, one pattern (band.c drums()),
         * as its keys latched side by side. Not a second machine: what it costs is the hits (audio-budget.md) */
        if (WHITE[k] >= 0) {
            uint16_t bit = (uint16_t)(1u << WHITE[k]);
            if (rh_held) set.rh_keys = (uint16_t)(set.rh_keys | rh_held | bit);
            else set.rh_keys = set.rh_keys == bit ? 0u : bit;
            rh_held |= bit;
        }
        else if (k == 1u) set.rh_xmask ^= 1u;
        else if (k == 3u) set.rh_xmask ^= 2u;
        else if (k == 5u) set.rh_xmask ^= 4u;
        /* the next five black keys: a part of the machine out and back (the bass drum, the snares, the hats, the low
         * percussion, the high): a busy rhythm's bottom by itself */
        else if (k == 8u || k == 10u || k == 13u || k == 15u || k == 17u)
            set.rh_xmask ^= (uint8_t)(8u << (k == 8u ? 0u : k == 10u ? 1u : k == 13u ? 2u : k == 15u ? 3u : 4u));
        else return;
        todo |= G_BANK; touch();
        return;
    }
    if (set.page == PG_PARTS) { fx_key(k, note, vel); return; }
    if (set.page == PG_FXSEQ) {                 /* the key's note, to the nearest step of the scale, for the event under
                                                 * the cursor (a free slot becomes a droplet); heard at once */
        if (fx_triplets()) return;
        md_band_fx_event_t *e = &set.fx[fx_cur % MD_BAND_FX_EVENTS];
        uint32_t d, best = 0, far = 999u;
        for (d = 0; d < MD_BAND_FX_DEGREES; d++) {
            int32_t gap = (int32_t)fx_event_key(d) - (int32_t)note;
            if (gap < 0) gap = -gap;
            if ((uint32_t)gap < far) { far = (uint32_t)gap; best = d; }
        }
        e->degree = (uint8_t)best;
        if (!e->sound) { e->sound = FX_DROP; e->chance = 100; }
        fx_audition();
        todo |= G_BANK; touch();
        return;
    }
    if (set.page == PG_STEPS && BACKING) { line_key((int32_t)k, vel); return; }   /* the bass line's step */
    if (set.page == PG_SONG && BACKING) { sections_key(k); return; }
    if (set.page == PG_STEPS) seq_write(note ? note : 1u);   /* step entry: written, and heard (the lead plays it below) */
    else if (set.latch) {                       /* the chord under the cursor: from the keys held (chord_from_keys) */
        chord_t *c = &set.chord[set.cursor];
        latch_keys |= 1u << k;
        chord_from_keys(c, note);
        cur_link = 0xffu;                       /* (played again now when stopped) */
        todo |= G_BANK; touch();
        return;
    }
    {   /* the keys play the page's part (strings, bass or lead); other pages the lead */
        uint8_t part = page_part();
        if (part == 0xffu || part == T_DRUMS || part == T_FX) part = T_LEAD;
        if (key_token[k]) (void)md_session_note_off(&S, key_track[k], MD_SOURCE_PANEL, key_token[k]);
        key_token[k] = 0;
        key_track[k] = part;
        if (part == T_LEAD && set.run) { run_start((uint8_t)(note > 127u ? 127u : note), (uint8_t)(vel > 0 && vel < 128 ? vel : 100), MD_SOURCE_PANEL, &key_token[k]); return; }
        (void)md_session_note_on(&S, part, MD_SOURCE_PANEL, (uint8_t)(note > 127u ? 127u : note),
                                 (uint8_t)(vel > 0 && vel < 128 ? vel : 100), 0, &key_token[k]);
    }
}
static void key_up(uint32_t k)
{
    /* the token and part from key-down, whatever the page now; a refused off becomes a source flush */
    if (k < 27u) latch_keys &= ~(1u << k);
    if ((int32_t)k == line_held) line_held = -1;
    if (k == 1u && gust_key) { gust_key = 0; wind_gust = 0; }
    if (k < 27u && WHITE[k] >= 0) rh_held &= (uint16_t)~(1u << WHITE[k]);
    if (k < 27u) run_key_up(&key_token[k]);
    if (k < 27u && key_token[k]) (void)md_session_note_off(&S, key_track[k], MD_SOURCE_PANEL, key_token[k]);
    if (k < 27u) key_token[k] = 0;
}
/* STEPS and SONG */
static char *put_key(char *p, uint32_t key)
{
    p = put_s(p, NOTE_NAME[key % 12u]);
    return key < 12u ? put_s(p, "-1") : put_u(p, key / 12u - 1u);
}
static void seq_write(uint32_t key)              /* a note (0: a rest) at the cursor, and on to the next step */
{
    sq.step[sq_cur % MD_BAND_SEQS][sq_step % MD_BAND_SEQ_STEPS] = (uint8_t)(key > 127u ? 127u : key);
    if (key) sq_last = (uint8_t)(key > 127u ? 127u : key);
    sq_step = (uint8_t)((sq_step + 1u) % MD_BAND_SEQ_STEPS);
    todo |= G_BANK;
    touch();
}
static void song_switch(uint32_t on)             /* on with no song yet: the sequence in hand, round */
{
    sq.on = (uint8_t)(on != 0);
    if (on && !(sq.song[0] >= 1u && sq.song[0] <= MD_BAND_SEQS)) sq.song[0] = (uint8_t)(sq_cur % MD_BAND_SEQS + 1u);
}
static void song_slot(int32_t d) { sq.song[sq_slot % MD_BAND_SONG_SLOTS] = clamp8((int32_t)sq.song[sq_slot % MD_BAND_SONG_SLOTS] + d, 0, MD_BAND_SEQS); }
/* the step playing of the sequence on the STEPS page (16: not this one, or stopped), and the song's slot playing */
static uint32_t seq_playing(uint32_t *slot_out)
{
    uint32_t slot = 0, into = 0, quarters, d;
    int now;
    if (slot_out) *slot_out = MD_BAND_SONG_SLOTS;
    if (!snap.running || !SONG_ON) return MD_BAND_SEQ_STEPS;
    now = md_band_song_at(sq.song, sq.div, snap.position.quarter / 4u, &slot, &into);
    if (now < 0) return MD_BAND_SEQ_STEPS;
    if (slot_out) *slot_out = slot;
    if ((uint32_t)now != sq_cur) return MD_BAND_SEQ_STEPS;
    quarters = into * 4u + snap.position.quarter % 4u;
    d = sq.div[now] % 3u;
    return (d == 0u ? quarters * 4u + snap.position.unit / 2400u : d == 1u ? quarters * 2u + snap.position.unit / 4800u : quarters) % MD_BAND_SEQ_STEPS;
}
/* a macro to a value: 0 INTENSITY, 2 BRIGHTNESS, 3 SPACE (-50 .. +50), 1 MOVEMENT (0 .. 100) */
static void macro_to(uint32_t k, int32_t v)
{
    uint8_t filter = AMBIENT || set.motion || sq.macro[M_BRIGHT];
    if (k == 1u) set.motion = clamp8(v, 0, 100);
    else sq.macro[k == 0u ? M_INTENSITY : k == 2u ? M_BRIGHT : M_SPACE] = (int8_t)((int32_t)clamp8(v + 50, 0, 100) - 50);
    /* (INTENSITY is levels, SPACE sends and the echo; MOVEMENT and BRIGHTNESS are motion()'s, which sends a cutoff
     * when it has moved; the strings' filter in or out is the scene's) */
    todo |= (k == 0u ? G_MIX : k == 3u ? G_MIX | G_ECHO : 0u) | (filter != (AMBIENT || set.motion || sq.macro[M_BRIGHT]) ? G_SCENE : 0u);
}
static void play_knob(uint32_t k, int32_t d)
{
    macro_to(k, k == 1u ? (int32_t)set.motion + 5 * d : (int32_t)sq.macro[k == 0u ? M_INTENSITY : k == 2u ? M_BRIGHT : M_SPACE] + 5 * d);
    touch();
}
static void sweep_knob(uint32_t resonance, int32_t d)
{
    if (resonance) sweep_res = clamp8(sweep_res + 4 * d, 0, 100);
    else {
        int32_t cut = sweep_cut + 15 * d;
        sweep_cut = cut < 0 ? 0 : cut > 990 ? 990 : cut;
    }
    sweep_send();
}
static void knob(uint32_t k, int32_t d)         /* KNOB1..4 on the page */
{
    if (fx_held && k < 2u) {                     /* FX held: KNOB1 sweeps the master cutoff, KNOB2 its resonance */
        fx_used = 1;
        sweep_knob(k, d);
        return;
    }
    if (fx_held) {                               /* FX held: KNOB3 the lead's phaser, KNOB4 the effects box's (0 off .. 10) */
        uint32_t lead = PH_LEAD, box = PH_BOX;
        if (k == 2) lead = clamp8((int32_t)lead + d, 0, 10);
        else box = clamp8((int32_t)box + d, 0, 10);
        set.phaser = (uint8_t)(lead | box << 4);
        fx_used = 1;
        todo |= G_SCENE;
        touch();
        return;
    }
    switch (set.page) {
    case PG_STRINGS:
        if (k == 0) set.str_att = clamp8(set.str_att + 2 * d, 0, 100);
        else if (k == 1) set.str_rel = clamp8(set.str_rel + 2 * d, 0, 100);
        else if (k == 2) set.str_ens = clamp8(set.str_ens + 5 * d, 0, 100);
        else set.str_ph = clamp8(set.str_ph + 5 * d, 0, 100);
        todo |= G_STRINGS;
        break;
    case PG_LEAD: {
        const arp_patch_t *q = &ARP_PATCHES[LEAD_BASE];
        if (k == 0) set.lead_cut = (int8_t)((int32_t)clamp8(set.lead_cut + 50 + 2 * d, 0, 100) - 50);
        else if (k == 1) set.lead_res = clamp8((set.lead_res == 255u ? q->reso : set.lead_res) + 2 * d, 0, 100);
        else if (k == 2) set.lead_glide = clamp8((set.lead_glide == 255u ? q->glide : set.lead_glide) + 2 * d, 0, 100);
        else { set.lvl[1] = clamp8(set.lvl[1] + 5 * d, 0, 100); todo |= G_MIX; break; }
        todo |= G_LEAD;
        break;
    }
    case PG_BASS:
        if (k == 0) { set.bass_cut = (int8_t)((int32_t)clamp8(set.bass_cut + 50 + 2 * d, 0, 100) - 50); todo |= G_BASS; }
        else if (k == 1 && BACKING) {           /* the line's swing, 50 (straight) .. 75 */
            ARR_MORE = (uint8_t)((ARR_MORE & 0x80u) | (uint32_t)clamp8((int32_t)(ARR_MORE & 31u) + d, 0, 25));
            todo |= G_BANK;
        }
        else if (k == 1) return;                /* the sweep: not in this version */
        else if (k == 2) { int32_t v = (int32_t)set.tempo + 2 * d; set.tempo = (uint16_t)(v < 40 ? 40 : v > 240 ? 240 : v); todo |= G_TEMPO; }
        else { set.lvl[2] = clamp8(set.lvl[2] + 5 * d, 0, 100); todo |= G_MIX; }
        break;
    case PG_DRUMS:
        if (k == 0) { int32_t v = (int32_t)set.tempo + 2 * d; set.tempo = (uint16_t)(v < 40 ? 40 : v > 240 ? 240 : v); todo |= G_TEMPO; break; }
        else if (k == 1) { set.lvl[3] = clamp8(set.lvl[3] + 5 * d, 0, 100); todo |= G_MIX; break; }
        else if (k == 2) set.rh_balance = clamp8(set.rh_balance + 5 * d, 0, 100);
        else set.rh_extra = clamp8(set.rh_extra + 10 * d, 0, 100);
        todo |= G_DRUMS;
        break;
    case PG_CHORDS: {
        chord_t *c = &set.chord[set.cursor];
        if (k == 0) { c->root = (uint8_t)(((int32_t)c->root + d) % 12 + 12) % 12; if (c->kind == CH_NONE) c->kind = CH_MIN; }
        else if (k == 1) c->kind = clamp8((int32_t)c->kind + d, 0, N_KINDS - 1);
        else if (k == 2) set.str_oct = clamp8(set.str_oct + d, 0, 4);
        else if (BACKING) {                      /* a backing: the bass's pattern on this chord, A..D */
            uint32_t at = set.cursor % MD_BAND_BACKING_CHORDS, to = clamp8((int32_t)CHORD_PAT(at) + d, 0, N_PATS - 1);
            if (set.cursor >= MD_BAND_BACKING_CHORDS) break;
            arr_edit();
            CHORD_PATS = (uint8_t)((CHORD_PATS & ~(3u << 2u * at)) | to << 2u * at);
            arr_changed();
            break;
        }
        else { set.lvl[0] = clamp8(set.lvl[0] + 5 * d, 0, 100); todo |= G_MIX; break; }
        if (cur_link == set.cursor) cur_link = 0xffu;   /* (the chord sounding changed: again) */
        todo |= G_BANK;
        break;
    }
    case PG_MIX:
        set.lvl[k] = clamp8(set.lvl[k] + 5 * d, 0, 100);
        todo |= G_MIX;
        break;
    case PG_PLAY:                                /* INTENSITY, MOVEMENT, BRIGHTNESS, SPACE */
        play_knob(k, d);
        return;
    case PG_PARTS:
        if (k == 0) { set.lvl_wind = clamp8(set.lvl_wind + 5 * d, 0, 100); break; }   /* wind_sweep sends it */
        else if (k == 1) { set.wind_col = clamp8(set.wind_col + 5 * d, 0, 100); todo |= G_FX; break; }
        else if (k == 2) set.lvl_fx = clamp8(set.lvl_fx + 5 * d, 0, 100);
        else { set.ec_lead = clamp8(set.ec_lead + 5 * d, 0, 100); todo |= G_ECHO; break; }
        todo |= G_MIX;
        break;
    case PG_FXSEQ: {
        if (fx_triplets()) return;
        md_band_fx_event_t *e = &set.fx[fx_cur % MD_BAND_FX_EVENTS];
        if (k == 0) e->at = clamp8((int32_t)(e->at % FX_SPAN) + d, 0, (int32_t)FX_SPAN - 1);
        else if (k == 1) {
            uint8_t was = e->sound;
            e->sound = clamp8((int32_t)e->sound + d, 0, N_FX_SOUNDS - 1);
            if (!was && e->sound) { if (!e->chance) e->chance = 100; if (!e->degree) e->degree = 10; }   /* a free slot: a note to hear */
        }
        else if (k == 2) e->degree = clamp8((int32_t)e->degree + d, 0, MD_BAND_FX_DEGREES - 1);
        else e->chance = clamp8((int32_t)e->chance + 5 * d, 0, 100);
        if (k == 1 || k == 2) fx_audition();
        todo |= G_BANK;
        break;
    }
    case PG_STEPS: {
        uint8_t *v = &sq.step[sq_cur % MD_BAND_SEQS][sq_step % MD_BAND_SEQ_STEPS];
        if (BACKING) { line_knob(k, d); break; }
        if (k == 0) {                            /* NOTE: a semitone a click; from a rest, the last key written */
            int32_t key = *v & 127u ? (int32_t)(*v & 127u) + d : (int32_t)sq_last;
            key = key < 1 ? 1 : key > 127 ? 127 : key;
            *v = (uint8_t)((uint32_t)key | (*v & MD_BAND_SEQ_TIE));
            sq_last = (uint8_t)key;
        }
        else if (k == 1) { if (*v & 127u) *v = (uint8_t)(d > 0 ? *v | MD_BAND_SEQ_TIE : *v & 127u); }
        else if (k == 2) sq.div[sq_cur % MD_BAND_SEQS] = clamp8((int32_t)sq.div[sq_cur % MD_BAND_SEQS] + d, 0, 2);
        else song_switch(d > 0);
        todo |= G_BANK;
        break;
    }
    case PG_SONG:
        if (BACKING) { sections_knob(k, d); return; }
        if (k == 0) song_slot(d);
        else if (k == 3) song_switch(d > 0);
        else return;
        todo |= G_BANK;
        break;
    default:
        if (k == 0) set.ec_fb = clamp8(set.ec_fb + 5 * d, 0, 100);
        else if (k == 1) set.ec_tone = clamp8(set.ec_tone + 5 * d, 0, 100);
        else if (k == 2) set.ec_str = clamp8(set.ec_str + 5 * d, 0, 100);
        else set.ec_lead = clamp8(set.ec_lead + 5 * d, 0, 100);
        todo |= G_ECHO;
        break;
    }
    touch();
}
static void chord_cursor(int32_t d) { set.cursor = (uint8_t)((((int32_t)set.cursor + d) % ARP_CHAIN) + ARP_CHAIN) % ARP_CHAIN; }
static void algo(int32_t d)                     /* ALGORITHM on the page */
{
    switch (set.page) {
    case PG_STRINGS: str_voice(clamp8((int32_t)set.str_reg + d, 0, STR_VOICES - 1)); todo |= G_SCENE | G_STRINGS; break;
    case PG_LEAD: {
        int32_t pos = ((int32_t)lead_pos() + d % (int32_t)N_LEAD_SOUNDS) % (int32_t)N_LEAD_SOUNDS;
        lead_select(pos < 0 ? pos + (int32_t)N_LEAD_SOUNDS : pos);
        break;
    }
    case PG_BASS: set.bass_patch = clamp8((int32_t)set.bass_patch + d, 0, ARP_N_PATCHES - 1); todo |= G_BASS_SOUND; break;
    case PG_DRUMS: {                            /* one rhythm of the twenty */
        uint32_t k;
        int32_t v;
        for (k = 0; k < 10u && !(set.rh_keys >> k & 1u); k++)
            ;
        v = (int32_t)(k < 10u ? k + 10u * set.rh_section : 6u) + d;
        v = v < 0 ? 0 : v > 19 ? 19 : v;
        set.rh_keys = (uint16_t)(1u << (v % 10));
        set.rh_section = (uint8_t)(v / 10);
        todo |= G_BANK;
        break;
    }
    case PG_CHORDS:
        if (BACKING) {                           /* the bars a chord: one or two, from the next bar line */
            arr_edit();
            ARR_FLAGS = (uint8_t)((ARR_FLAGS & ~3u) | (d > 0 ? 2u : 1u));
            todo |= running ? G_BANK_BAR : G_BANK;
        } else chord_cursor(d);
        break;
    case PG_MIX: set.reverb = clamp8(set.reverb + 5 * d, 0, 100); todo |= G_MIX; break;
    case PG_PLAY:                                /* the key, a semitone a click, from the next bar line */
        key_step(d);
        return;                                  /* (nothing of the setup changed yet) */
    case PG_PARTS: set.lead_rev = clamp8(set.lead_rev + 5 * d, 0, 100); todo |= G_MIX; break;
    case PG_FXSEQ: fx_pattern_to(d); break;
    case PG_STEPS:                               /* the sequence, A..D; a backing's bass pattern, A..D */
        sq_cur = clamp8((int32_t)sq_cur + d, 0, BACKING ? N_PATS - 1 : MD_BAND_SEQS - 1);
        if (BACKING) sq_step = (uint8_t)(sq_step % PAT_LEN(LCUR));
        break;
    case PG_SONG:
        if (BACKING) { order_switch(d > 0); break; }
        song_slot(d); todo |= G_BANK; break;
    default: set.ec_div = clamp8((int32_t)set.ec_div + d, 0, 6); todo |= G_ECHO; break;
    }
    touch();
}
static void ui(uint32_t ev, int32_t arg)
{
    uint32_t id = HB_EV_ID(ev);
    switch (HB_EV_KIND(ev)) {
    case HB_EV_KEY_DOWN: key_down(id, arg); return;
    case HB_EV_KEY_UP: key_up(id); return;
    case HB_EV_BTN_DOWN:
        switch (id) {
        case HB_BTN_EDIT: page_to(PG_STRINGS); break;
        case HB_BTN_GLO: page_to(set.page == PG_LEAD ? PG_PLAY : PG_LEAD); break;   /* round: LEAD, PLAY */
        case HB_BTN_ENV: page_to(PG_BASS); break;
        case HB_BTN_LFO: page_to(PG_DRUMS); break;
        case HB_BTN_SEQ:                         /* round: CHORDS, STEPS, SONG (a backing: CHORDS, its bass, SECTIONS) */
            page_to(set.page == PG_CHORDS ? PG_STEPS : set.page == PG_STEPS ? PG_SONG : PG_CHORDS);
            break;
        case HB_BTN_FX: fx_held = 1; fx_used = 0; break;   /* the page changes on release, if no knob was turned */
        case HB_BTN_SEL:
            if (set.page == PG_PARTS) {          /* the background parts round: none, the box's run, the lead's phrase, both */
                uint32_t bg = ((uint32_t)set.amb_arp | (uint32_t)set.phrase << 1) + 1u;   /* (then each phrase, without and with) */
                if (running) band(0);
                set.amb_arp = (uint8_t)(bg & 1u); set.phrase = (uint8_t)((bg >> 1) % (MD_BAND_PHRASES + 1u));
                todo |= G_BANK;
                touch();
            } else if (set.page == PG_SONG && BACKING) arr_factory();   /* the arrangement as the factory has it (OCT-: back) */
            else if (set.page == PG_PLAY) {      /* the macros back to the setup's own */
                macro_to(0, 0); macro_to(2, 0); macro_to(3, 0);
                macro_to(1, SETUPS[set.setup % N_SETUPS].motion);
                touch();
            } else solo_toggle();
            break;
        case HB_BTN_PLAY: play_toggle(); break;
        case HB_BTN_REC:
            if (set.page == PG_STEPS && BACKING) { line_rec = !line_rec; break; }   /* the keys write where the bar is */
            set.latch = !set.latch; latch_keys = 0; if (set.latch) page_to(PG_CHORDS); touch(); break;
        case HB_BTN_ARP:                         /* FX SEQ: how the event is played, round, and heard; else: all notes off */
            if (set.page == PG_FXSEQ && set.fx[fx_cur % MD_BAND_FX_EVENTS].sound) {
                md_band_fx_event_t *e = &set.fx[fx_cur % MD_BAND_FX_EVENTS];
                e->how = (uint8_t)((e->how + 1u) % MD_BAND_FX_HOWS);
                todo |= G_BANK;                  /* (ONCE is in the pattern, the others are not) */
                fx_audition();
                touch();
            } else if (set.page == PG_STEPS && BACKING) line_write(line_held >= 0 ? line_tie() : 0u);   /* a rest; with the
                                                 * key that wrote the step before still down: that note held on */
            else if (set.page == PG_STEPS) seq_write(0);   /* a rest, and on */
            else notes_off();
            break;
        case HB_BTN_SAVE: save_all(); break;
        case HB_BTN_LEFT: section_step(-1); break;    /* an SMK-37: the section before, the next one, on any page */
        case HB_BTN_RIGHT: section_step(1); break;
        case HB_BTN_FADER_BANK: fader_bank = !fader_bank; break;
        case HB_BTN_KNOB_BANK:                   /* to the PLAY page, and back to where it was opened from */
            if (set.page != PG_PLAY) { play_back = set.page; page_to(PG_PLAY); }
            else page_to(play_back < N_PAGES && play_back != PG_PLAY ? play_back : PG_LEAD);
            break;
        case HB_BTN_OCT_DOWN:
            if (BACKING && (set.page == PG_STEPS || set.page == PG_SONG)) { arr_undo(); break; }
            if (set.page == PG_DRUMS) { set.rh_section = 0; todo |= G_BANK; }
            else if (set.oct > 0) set.oct--;
            octave_tell();
            touch();
            break;
        case HB_BTN_OCT_UP:
            if (BACKING && set.page == PG_STEPS) { line_copy(); break; }
            if (BACKING && set.page == PG_SONG) break;
            if (set.page == PG_DRUMS) { set.rh_section = 1; todo |= G_BANK; }
            else if (set.oct < 6u) set.oct++;
            octave_tell();
            touch();
            break;
        default: break;
        }
        return;
    case HB_EV_BTN_UP:
        if (id == HB_BTN_FX) {
            if (fx_held && !fx_used)             /* round: MIX, PARTS, FX SEQ, ECHO */
                page_to(set.page == PG_MIX ? PG_PARTS : set.page == PG_PARTS ? PG_FXSEQ : set.page == PG_FXSEQ ? PG_ECHO : PG_MIX);
            fx_held = 0;
        }
        return;
    case HB_EV_ENC:
        if (smk && (running || restart) && arg) {
            /* The SMK's first knob is host volume. Use its other top-row knobs as a fixed live layout. */
            if (id == HB_ENC_SELECT || id == HB_ENC_ALGORITHM) {
                if (fx_held) fx_used = 1;
                sweep_knob(id == HB_ENC_ALGORITHM, arg);
                return;
            }
            if (id == HB_ENC_PRESETS) {
                if (fx_held) fx_used = 1;
                set.lvl[1] = clamp8((int32_t)set.lvl[1] + 5 * arg, 0, 100);
                todo |= G_MIX;
                touch();
                return;
            }
            if (!fx_held && id >= HB_ENC_KNOB1 && id <= HB_ENC_KNOB4) {
                play_knob(id - HB_ENC_KNOB1, arg);
                return;
            }
        }
        switch (id) {
        case HB_ENC_ALGORITHM: algo(arg); return;
        case HB_ENC_PRESETS:                     /* on every page: the setup, as far as it was turned, round them all */
            if (arg) setup_to((uint32_t)((((int32_t)set.setup + arg) % (int32_t)N_SETUPS + (int32_t)N_SETUPS) % (int32_t)N_SETUPS));
            return;
        case HB_ENC_SELECT:
            if (set.page == PG_CHORDS) { chord_cursor(arg); touch(); }
            else if (set.page == PG_PLAY && arg) section_step(arg);   /* the section for the next bar line */
            else if (set.page == PG_STEPS) {
                int32_t len = BACKING ? (int32_t)PAT_LEN(LCUR) : 16;
                sq_step = (uint8_t)((((int32_t)sq_step + arg) % len + len) % len); touch();
            }
            else if (set.page == PG_SONG && BACKING) { sec_cur = clamp8((int32_t)sec_cur + arg, 0, N_SECTIONS - 1); touch(); }
            else if (set.page == PG_SONG) { sq_slot = clamp8((int32_t)sq_slot + arg, 0, MD_BAND_SONG_SLOTS - 1); touch(); }
            else if (set.page == PG_LEAD) { set.run = clamp8((int32_t)set.run + arg, 0, N_RUNS - 1); touch(); }
            else if (set.page == PG_BASS && !AMBIENT && !BACKING && arg) {   /* the 1601 sequence (BAND's only) */
                set.bass_seq = clamp8((int32_t)set.bass_seq + arg, 0, ARP_N_SEQS - 1); set.bass_sweep = 255;
                set.tempo = ARP_SEQS[set.bass_seq].tempo; todo |= G_BANK | G_TEMPO; touch();
            }
            else if (set.page == PG_PARTS) { set.fx_speed = (int8_t)((int32_t)clamp8(set.fx_speed + 4 + arg, 0, 8) - 4); touch(); }
            else if (set.page == PG_FXSEQ && arg && !fx_triplets()) {   /* the event under the cursor, heard as it is chosen */
                fx_cur = clamp8((int32_t)fx_cur + arg, 0, MD_BAND_FX_EVENTS - 1);
                fx_audition();
            }
            else if (set.page == PG_ECHO && arg) { set.hall = clamp8((int32_t)set.hall + arg, 0, N_HALLS - 1); todo |= G_SCENE; touch(); }
            else if (set.page == PG_MIX) {
                uint8_t was_on = set.motion != 0;
                set.motion = clamp8(set.motion + 5 * arg, 0, 100);
                if (was_on != (set.motion != 0)) todo |= G_SCENE;   /* the strings' filter in or out in BAND */
                touch();
            }
            return;
        default:
            if (id >= HB_ENC_KNOB1 && id <= HB_ENC_KNOB4) knob(id - HB_ENC_KNOB1, arg);
            return;
        }
    default: return;
    }
}
/* An SMK-37 (or any controller): its 16 pads (notes 36..51, channel 10) play the band.
 *   bottom row 36..40  mute / unmute bass, lead, strings, drums, the effects box; 41 everyone back (mutes, solo)
 *              42      the next setup; 43 PLAY / STOP
 *   top row    44..47  the section for the next bar line: INTRO, MAIN, LIFT, OUTRO
 *              48, 49  the key a semitone down, up, from the next bar line
 *              50      a gust: the wind at full while held; 51 a glass bell (note 84 on the box)
 * (The top row was the box's five hits, the gust and two bells until the sections had a place: the box's hits are
 * the PARTS page's keys.) */
static void pad(uint32_t k, uint32_t vel, md_source_id_t source)
{
    if (k == 14u) { wind_gust = vel != 0; return; }
    if (k == 15u) {
        md_note_token_t *slot = &midi_token[9][36u + k];
        if (*slot) (void)md_session_note_off(&S, T_FX, source, *slot);
        *slot = 0;
        if (vel) (void)md_session_note_on(&S, T_FX, source, 84, (uint8_t)vel, 0, slot);
        return;
    }
    if (!vel) return;                            /* the rest act on the hit */
    if (k >= 8u && k <= 11u) { section_ask(k - 8u); return; }
    if (k == 12u || k == 13u) { key_step(k == 12u ? -1 : 1); return; }
    if (k < 5u) {
        uint8_t on = (uint8_t)!(muted >> k & 1u);
        if (!command(MD_CMD_MUTE, (uint8_t)k, 0, on)) muted = (uint8_t)(on ? muted | 1u << k : muted & ~(1u << k));
    } else if (k == 5u) {
        uint32_t t;
        for (t = 0; t < MD_TRACKS; t++) if ((muted >> t & 1u) && !command(MD_CMD_MUTE, (uint8_t)t, 0, 0)) muted &= (uint8_t)~(1u << t);
        if (solo_track != 0xffu && !command(MD_CMD_SOLO, solo_track, 0, 0)) solo_track = 0xffu;
    } else if (k == 6u) setup_to(set.setup + 1u);   /* the next setup */
    else if (k == 7u) play_toggle();
    touch();
}
static void midi(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint32_t ch = st & 15u;
    md_source_id_t source = (md_source_id_t)(MD_SOURCE_MIDI_BASE + ch);
    d1 &= 127u;
    switch (st & 0xF0u) {
    case 0x90:
        if (ch == 9u && d1 >= 36u && d1 <= 51u) { pad(d1 - 36u, d2, source); break; }
        if (d2 && set.page == PG_STEPS && BACKING && outer_key(d1) != 99) { line_key(outer_key(d1), (int32_t)d2); break; }   /* an SMK-37's outer key on the bass line */
        if (d2) { lead_on((uint8_t)d1, (uint8_t)d2, source, &midi_token[ch][d1]); break; }
        /* velocity 0 is off */
        /* fall through */
    case 0x80:
        if ((st & 0xF0u) == 0x80u && ch == 9u && d1 >= 36u && d1 <= 51u) { pad(d1 - 36u, 0, source); break; }
        if (outer_key(d1) != 99) {               /* (a note it sounded on the bass, whatever the page now) */
            md_note_token_t *slot = &outer_token[outer_key(d1) < 0 ? outer_key(d1) + 5 : outer_key(d1) - 22];
            if (*slot) { (void)md_session_note_off(&S, T_BASS, MD_SOURCE_PANEL, *slot); *slot = 0; break; }
        }
        lead_off(source, &midi_token[ch][d1]);
        break;
    case 0xE0: {                                 /* the pitch wheel: the lead, two semitones either way (the 2600 and
                                                  * the Synthex; the harmonic voice has no bend) */
        md_command_t c = {.kind = MD_CMD_EVENT};
        c.event = (md_event_t){.kind = MD_EVENT_BEND, .track = T_LEAD, .source = source};
        c.event.data.value = ((int32_t)(d1 | (d2 & 127u) << 7) - 8192) * 16;
        (void)md_session_submit(&S, &c);
        break;
    }
    case 0xC0: if (d1 < N_LEAD_SOUNDS) { lead_select((int32_t)d1); touch(); } break;   /* 0 SOFT, 1 HARP, 2..11 */
    case 0xB0:
        if (d1 == 74u) { set.lead_cut = (int8_t)((int32_t)d2 * 100 / 127 - 50); todo |= G_LEAD; touch(); }
        else if (d1 == 7u) { set.lvl[1] = (uint8_t)(d2 * 100u / 127u); todo |= G_MIX; touch(); }
        else if (d1 == 123u || d1 == 120u) notes_off();
        else if (d1 >= 70u && d1 <= 73u && fader_bank) {   /* FADER BANK lit: the PLAY page's four knobs */
            int32_t v = (int32_t)((d2 * 100u + 63u) / 127u);
            macro_to(d1 - 70u, d1 == 71u ? v : v - 50);
            touch();
        }
        else if (d1 >= 70u && d1 <= 73u) {       /* the SMK-37's faders: strings, bass, drums, the effects box */
            uint8_t v = (uint8_t)(d2 * 100u / 127u);
            if (d1 == 70u) set.lvl[0] = v; else if (d1 == 71u) set.lvl[2] = v; else if (d1 == 72u) set.lvl[3] = v;
            else set.lvl_fx = v;
            todo |= G_MIX; touch();
        }
        else if (d1 == 1u) {                     /* the mod wheel closes the master low-pass */
            sweep_cut = 990 - (int32_t)d2 * 6;     /* full travel: about 230, dark but not gone */
            sweep_send(); touch();
        }
        else if (d1 == 64u) {                    /* the sustain pedal holds the lead */
            md_command_t c = {.kind = MD_CMD_SUSTAIN, .track = T_LEAD, .value = d2 >= 64u};
            c.event.source = source;
            (void)md_session_submit(&S, &c);
        }
        break;
    default: break;
    }
}
static void note(uint32_t ch, uint32_t key, uint32_t vel) { midi((vel ? 0x90u : 0x80u) | (ch & 15u), key, vel); }
static void cc(uint32_t ch, uint32_t num, uint32_t val) { midi(0xB0u | (ch & 15u), num, val); }

/* ---- the sound: the session renders and mixes everything */
static void render(int32_t *out, uint32_t n)
{
    while (n) {
        uint32_t span = n > MD_MAX_RENDER_FRAMES ? MD_MAX_RENDER_FRAMES : n;
        (void)md_session_render(&S, out, span);
        out += 2u * span;
        n -= span;
    }
}

static int init(const hb_host_t *h)
{
    md_session_config_t c = {0};
    md_band_settings_t b;
    uint32_t k;
    H = h;
    scene_transfer = SCENE_IDLE;
    scene_preview = 0;
    sx_ring = (uint32_t)md_synthex_find("Ring mod.");   /* (the factory bank has it: synthex_test) */
    for (k = 0; k < N_SETUPS; k++) { factory(k); store.s[k] = set; }   /* the factory's, unless bank 1 has them */
    if (HB_HOST_HAS(H, bank_load_n)) {
        static set_t loaded[N_SETUPS];
        uint32_t magic = 0;
        int got = H->bank_load_n(1, &store, sizeof store);
        /* a bank of fewer setups (one saved before a setup was added at the end) is the first of these: the rest stay
         * the factory's */
        if (got >= (int)(4u + sizeof(set_t)) && got <= (int)sizeof store && ((uint32_t)got - 4u) % sizeof(set_t) == 0u &&
            store.magic == SETUPS_MAGIC) magic = 1;
        if (!magic) {                            /* none, or another layout: the factory's again */
            for (k = 0; k < N_SETUPS; k++) { factory(k); loaded[k] = set; }
            for (k = 0; k < N_SETUPS; k++) store.s[k] = loaded[k];
        }
    }
    for (k = 0; k < N_SETUPS; k++) { set = store.s[k]; set.setup = (uint8_t)k; sanitize(); store.s[k] = set; }
    if (HB_HOST_HAS(H, bank_load_n)) {           /* every setup's sequences, if SAVE kept them (fewer setups: as bank 1) */
        int got = H->bank_load_n(2, &sq_store, sizeof sq_store);
        if (!(got >= (int)(4u + sizeof(seq_t)) && got <= (int)sizeof sq_store && ((uint32_t)got - 4u) % sizeof(seq_t) == 0u &&
              sq_store.magic == SEQS_MAGIC))
            for (k = 0; k < sizeof sq_store; k++) ((uint8_t *)&sq_store)[k] = 0;
    }
    for (k = 0; k < N_SETUPS; k++) seq_sanitize(&sq_store.s[k], k);
    for (k = 0; k < N_SETUPS; k++) kept[k] = keep_hash(&store.s[k], &sq_store.s[k]);   /* (the record may be newer) */
    {
        /* the record: settings and sequences (240 bytes); or 0.1.0's, the settings alone (the host gives a record
         * only at the length it was saved with) */
        uint32_t with = !H->load(&record, sizeof record) && record.set.magic == SET_MAGIC;
        if (with) set = record.set;
        else if (H->load(&set, sizeof set) || set.magic != SET_MAGIC) {
            set = store.s[0];                    /* DRIFT, on the LEAD page: the keys play over it */
            set.page = PG_LEAD;
        }
        sanitize();
        sq = with ? record.sq : sq_store.s[set.setup % N_SETUPS];
        seq_sanitize(&sq, set.setup);
        sq_store.s[set.setup % N_SETUPS] = sq;
    }
    store.s[set.setup] = set;                    /* the record is the newest of its setup */
#ifdef MD_STRESS_HOOK
    MD_STRESS_HOOK(3, 0);                        /* tests/stress only: the case's scene, before anything is built */
#endif
    /* the instruments and effects, caller-owned; then the session around them */
    if (md_instrument_init(&inst[T_BASS], &MD_ARP2600, &bass_state, sizeof bass_state, MD_SAMPLE_RATE) ||
        md_instrument_init(&inst[T_LEAD], &MD_ARP2600, &lead_state, sizeof lead_state, MD_SAMPLE_RATE) ||
        md_instrument_init(&inst[T_STRINGS], &MD_EMINENT, &strings_state, sizeof strings_state, MD_SAMPLE_RATE) ||
        md_instrument_init(&inst[T_DRUMS], &MD_MINIPOPS, &drums_state, sizeof drums_state, MD_SAMPLE_RATE) ||
        md_effect_init(&echo_fx, &MD_FX_ECHO, &echo_state, sizeof echo_state, MD_SAMPLE_RATE) ||
        md_effect_init(&reverb_fx, &MD_FX_REVERB, &reverb_state, sizeof reverb_state, MD_SAMPLE_RATE) ||
        md_effect_init(&master_fx, &MD_FX_FILTER, &master_state, sizeof master_state, MD_SAMPLE_RATE) ||
        md_effect_init(&warm_fx, &MD_FX_FILTER, &warm_state, sizeof warm_state, MD_SAMPLE_RATE) ||
        md_effect_init(&lead_ph_fx, &MD_FX_PHASER, &lead_ph_state, sizeof lead_ph_state, MD_SAMPLE_RATE) ||
        md_effect_init(&box_ph_fx, &MD_FX_PHASER, &box_ph_state, sizeof box_ph_state, MD_SAMPLE_RATE) ||
        md_instrument_init(&inst[T_FX], &MD_ELECTRONIC_FX, &fx_state, sizeof fx_state, MD_SAMPLE_RATE) ||
        md_instrument_init(&sx, &MD_SYNTHEX, &sx_state, sizeof sx_state, MD_SAMPLE_RATE) ||
        md_instrument_init(&hm, &MD_HARMONIC, &hm_state, sizeof hm_state, MD_SAMPLE_RATE) ||
        md_instrument_init(&ens, &MD_ENSEMBLE, &ens_state, sizeof ens_state, MD_SAMPLE_RATE)) {
        H->log("orrery: an instrument or effect failed to start");
        return 1;
    }
    /* the presets before the session, which reads them as its parameter bases */
    if (md_sound_apply(&inst[T_BASS], MD_ARP_SETTINGS_VERSION, MD_ARP2600.presets[set.bass_patch % ARP_N_PATCHES].settings, MD_ARP_SETTINGS_BYTES) ||
        md_sound_apply(&inst[T_LEAD], MD_ARP_SETTINGS_VERSION, lead_settings(), MD_ARP_SETTINGS_BYTES) ||
        md_effect_param(&reverb_fx, MD_REVERB_ALGORITHM, MD_REVERB_HALL) || md_effect_param(&reverb_fx, MD_REVERB_SIZE, 70) ||
        md_effect_param(&reverb_fx, MD_REVERB_DAMPING, 50) ||
        /* the strings' warming filter: a gentle low-pass near 3.5 kHz (AMBIENT; bypassed in BAND) */
        md_effect_param(&warm_fx, MD_FILTER_CUTOFF, 745) || md_effect_param(&warm_fx, MD_FILTER_RESONANCE, 10) ||
        /* the two phasers: slow, deep, with the feedback that gives the sweep its voice; not at the strings' rate,
         * so the three do not turn together. FX + KNOB3 / KNOB4 is how much of each is heard */
        md_effect_param(&lead_ph_fx, MD_PHASER_RATE, 37) || md_effect_param(&lead_ph_fx, MD_PHASER_DEPTH, 80) ||
        md_effect_param(&lead_ph_fx, MD_PHASER_FEEDBACK, 55) || md_effect_param(&lead_ph_fx, MD_PHASER_MIX, 0) ||
        md_effect_param(&box_ph_fx, MD_PHASER_RATE, 21) || md_effect_param(&box_ph_fx, MD_PHASER_DEPTH, 85) ||
        md_effect_param(&box_ph_fx, MD_PHASER_FEEDBACK, 60) || md_effect_param(&box_ph_fx, MD_PHASER_MIX, 0)) return 1;
    band_settings(&b);
    if (md_band_build(&b, &first_bank, &chain, &report)) return 1;
    for (k = 0; k < MD_TRACKS; k++) c.instrument[k] = &inst[k];
    c.bus[MD_MIX_BUS_ECHO] = &echo_fx;
    c.bus[MD_MIX_BUS_REVERB] = &reverb_fx;
    c.master = &master_fx;                       /* the master sweep: bypassed until a page asks for it */
    c.insert[T_STRINGS][0] = &warm_fx;
    c.insert[T_LEAD][0] = &lead_ph_fx;
    c.insert[T_FX][0] = &box_ph_fx;
    c.alternate[T_LEAD] = &sx;
    c.third[T_LEAD] = &hm;
    c.alternate[T_STRINGS] = &ens;
    /* five parts are over one core's budget: some render on the second core
     * while this one renders the rest; the session does it here when the core is not available */
#ifdef ORRERY_ONE_CORE                        /* (a timing build: every part's own cost, in fm1-emu too) */
    if (0) {
#else
    if (HB_HOST_HAS(H, c1_wait) && H->c1_wait && H->c1_run) {
#endif
        c.parallel.run = H->c1_run;
        c.parallel.wait = H->c1_wait;
        c.parallel_track = T_STRINGS;
        /* the parts shared between the cores by what each costs, block by block (the session, with the host's
         * counter): a setup's dear part is not always the same one (the Synthex as the lead, a wave with gulls
         * from the effects box), and fm1-emu cannot tell (its second core costs next to nothing). They start
         * with the strings and the box on core 1. Any part may go to either core: there is one Eminent, one
         * ENSEMBLE and one Synthex, and the 2600 keeps nothing outside its state. */
#ifndef ORRERY_CORE1
#define ORRERY_CORE1 ((1u << T_STRINGS) | (1u << T_FX))
#endif
        c.parallel_mask = (uint8_t)(ORRERY_CORE1);
#ifndef ORRERY_FIXED_CORES
        if (HB_HOST_HAS(H, ticks)) { c.parallel.ticks = H->ticks; c.parallel_balance = 1; }
#endif
    } else c.parallel_track = 0xffu;
    c.bank = &first_bank;
    c.bpm_q8 = (uint16_t)(set.tempo * 256u);
#ifdef MD_STRESS_HOOK
    MD_STRESS_HOOK(0, &c);                       /* tests/stress only: change bindings before the session */
#endif
    if (md_session_init(&S, &c)) { H->log("orrery: the session failed to start"); return 1; }
    reverb_room();
    smk = HB_HOST_HAS(H, board) && H->board == HB_BOARD_SMK37;
    octave_tell();
    for (k = 0; k < 27u; k++) key_token[k] = 0;
    for (k = 0; k < 10u; k++) outer_token[k] = 0;
    for (k = 0; k < 16u * 128u; k++) midi_token[k / 128u][k % 128u] = 0;
    n_chord_on = 0;
    running = 0;
    cur_link = 0xffu;
    dirty = 0;
    wind_sent = -1;
    todo = G_SCENE | G_LEAD | G_BASS | G_STRINGS | G_DRUMS | G_FX | G_MIX | G_ECHO;
    pump();                                      /* the ring is empty: all of it fits before the first block */
#ifdef MD_STRESS_HOOK
    MD_STRESS_HOOK(1, &c);                       /* tests/stress only: the stress case's bank, notes and start */
#endif
    H->log("orrery: strings, lead, bass, drums on one session");
    return 0;
}
static void release(void)
{
    md_command_t p = {.kind = MD_CMD_EVENT};
    p.event = (md_event_t){.kind = MD_EVENT_PANIC, .track = MD_ALL_TRACKS, .source = MD_SOURCE_NONE};
    (void)md_session_submit(&S, &p);
}

HB_DESC = {HB_ABI, "ORRERY", init, release, note, cc, render, ui, draw, 0, 0, HB_F_SCREEN | HB_F_PANEL | HB_F_XBTN | HB_F_DATA, midi, scene_data};
