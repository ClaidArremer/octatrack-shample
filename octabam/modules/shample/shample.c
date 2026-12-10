/* SPDX-License-Identifier: GPL-2.0-or-later
 * SHAMPLE for Octatrack: FUNC + REC3 prints the main output to the card, bar to bar. By Robbie.
 *
 * A thin layer on STEM REC (octabam's stems module), which already streams MAIN to a WAV while the
 * sequencer plays. FUNC + REC3: STEM REC is set to MAIN alone at 24 bits and armed, held until the
 * next bar's first frame (the master step, 0x800065b4, reaching a multiple of 16); FUNC + REC3 again
 * stops it at the next bar. Stopped, the take starts with PLAY (bar 1). The file is
 * <set>/AUDIO/SHAMPLE/SHAMPLE YYMMDD-HHMM.wav (a second in the minute -2, ...), with STEM REC's
 * .ot beside it. STEM REC's own source choices come back once the take has started.
 *
 * shp_frame runs at the top of STEM REC's frame hook (the audio interrupt): no calls there, the
 * popups wait for the UI timer.
 */
#include <stdint.h>

#define TOAST     ((void (*)(const char *, int))0x4005a2b8)
#define TIMER     ((int (*)(uint32_t, void (*)(void)))0x40031a0c)   /* periodic, ~8.3 ms ticks */
#define FUNC_HELD (*(volatile int32_t *)0x46c7dd26)
#define TRANSPORT (*(volatile int32_t *)0x800065b8)     /* 1 while the sequencer plays */
#define MSTEP     (*(volatile uint16_t *)0x800065b4)    /* the master step now playing */

extern volatile int32_t stems_state, stems_status, stems_tracks, stems_fmt;
extern volatile int32_t stems_shp_hold, stems_shp_take;
extern volatile int32_t stems_shp_len;          /* the take's exact length in samples, 0 = STEM REC's own */
extern const char *volatile stems_fmt_pool, *volatile stems_fmt_take;
extern const char shp_pool[], shp_take[];
extern void stems_action(void);

enum { ST_IDLE, ST_ARMED, ST_RECORDING, ST_FINISHING };
enum { S_OFF, S_WAIT, S_REC, S_STOP };
enum { M_NONE, M_REC, M_SAVED, M_FAILED };

/* The master step leads the sound: a trig's audio reaches MAIN 952 samples (59.5 frames of 16) after
 * its step is published, measured under the port at 120 (a kick on step 1, its onset 952 samples into
 * every bar of a take started at the step). So a bar edge acts LEAD frames after its step: the take
 * then starts 24 samples ahead of the downbeat (measured), and stops as far ahead of the next one.
 * The first step after PLAY is published as the transport starts, its sound about 61 samples later:
 * LEAD0 frames, 32 samples ahead (measured). */
#define LEAD  59
#define LEAD0 3

/* The bar is rarely a whole number of 16-sample frames (at 120, 5,512.5), and STEM REC stops on a frame. So the
 * take runs TAIL frames past its last bar and STEM REC cuts the file to the bars' exact length in samples: 44,100 x
 * 240 / BPM a bar, from the tempo each bar started at (TEMPO24 = BPM x 24, so 254,016,000 / TEMPO24). */
#define TEMPO24 (*(volatile int32_t *)0x8000181c)
#define BAR_NUM 254016000UL
#define TAIL  3

struct shp {
    volatile int32_t s;                 /* S_OFF .. S_STOP */
    volatile int32_t last;              /* the master step the last frame saw, -1 stopped */
    volatile int32_t cd;                /* frames to the bar's sound, after its edge */
    volatile int32_t restore;           /* STEM REC's choices to put back */
    int32_t tracks, fmt;
    const char *pool, *take;            /* STEM REC's own folder and name formats */
    volatile int32_t msg;               /* a popup for the UI timer */
    int32_t timer;                      /* the UI tick: started at the first press, left running */
    int32_t swallow;                    /* REC3's release goes with a press we took */
    uint32_t len, rem, lt;              /* the bars so far: samples, the remainder, its divisor */
    int32_t t24;                        /* the tempo the bar now recording started at */
    volatile int32_t tail;              /* frames still to record past the last bar */
};
struct shp shp_s = { S_OFF, -1, 0, 0, 0, 0, 0, 0, M_NONE, -1, 0, 0, 0, 0, 0, 0 };

static void add_bar(struct shp *p)      /* the bar just ended, at the tempo it started at */
{
    uint32_t t = p->t24 > 0 ? (uint32_t)p->t24 : 2880u;
    p->len += BAR_NUM / t;
    p->rem += BAR_NUM % t;
    p->lt = t;
    if (p->rem >= t) {
        p->rem -= t;
        p->len++;
    }
    p->t24 = TEMPO24;
}

static void put_back(void)
{
    struct shp *p = &shp_s;
    if (p->restore) {
        stems_tracks = p->tracks;
        stems_fmt = p->fmt;
        p->restore = 0;
    }
}

/* every frame, in the audio interrupt, before STEM REC looks at its state */
void shp_frame(void)
{
    struct shp *p = &shp_s;
    int edge = 0;
    if (TRANSPORT == 1) {
        int st = MSTEP;
        if (st != p->last && (st & 15) == 0)
            p->cd = p->last < 0 ? LEAD0 : LEAD;  /* the bar's step: its sound comes later */
        p->last = st;
        if (p->cd > 0 && --p->cd == 0)
            edge = 1;                           /* the bar, as it sounds */
    } else {
        p->last = -1;
        p->cd = 0;
    }
    switch (p->s) {
    case S_WAIT:
        if (stems_state != ST_ARMED) {          /* cancelled */
            put_back();
            stems_shp_hold = 0;
            p->s = S_OFF;
        } else if (edge) {
            stems_shp_hold = 0;                 /* STEM REC starts on this very frame */
            p->s = S_REC;
            p->msg = M_REC;
            p->len = p->rem = 0;
            p->t24 = TEMPO24;
            p->tail = 0;
            stems_shp_len = 0;
        }
        break;
    case S_REC:
    case S_STOP:
        if (stems_state == ST_RECORDING)
            put_back();                         /* latched at the start: STEM REC's own choices back */
        if (edge && stems_state == ST_RECORDING && !p->tail) {
            add_bar(p);
            if (p->s == S_STOP) {               /* the last bar: TAIL frames more, then cut to the bars */
                stems_shp_len = (int32_t)(p->len + (2 * p->rem >= p->lt ? 1 : 0));
                p->tail = TAIL;
            }
        }
        if (p->tail > 0 && stems_state == ST_RECORDING && --p->tail == 0)
            stems_state = ST_FINISHING;         /* the next bar's first TAIL frames go, cut by STEM REC */
        if (stems_state == ST_IDLE) {           /* saved, or failed */
            stems_shp_len = 0;
            p->tail = 0;
            put_back();
            p->msg = stems_status ? M_FAILED : M_SAVED;
            p->s = S_OFF;
        }
        break;
    default:
        break;
    }
}

static void shp_tick(void)
{
    struct shp *p = &shp_s;
    int m = p->msg;
    p->msg = M_NONE;
    if (m == M_REC) TOAST("SHAMPLE RECORDING", 0x30);
    else if (m == M_SAVED) TOAST("SHAMPLE SAVED", 0x30);
    else if (m == M_FAILED) TOAST("SHAMPLE FAILED", 0x30);
    if (p->s == S_OFF && stems_shp_take && stems_state == ST_IDLE) {
        stems_shp_take = 0;                     /* STEM REC names its own takes again */
        stems_fmt_pool = p->pool;
        stems_fmt_take = p->take;
    }
}

/* REC3 pressed or released (hooks.s): 1 = ours, stock's handler never sees it */
int shp_key(int code, int press)
{
    struct shp *p = &shp_s;
    if (code != 0x36)
        return 0;
    if (!press) {
        if (p->swallow) {
            p->swallow = 0;
            return 1;
        }
        return 0;
    }
    if (!FUNC_HELD) {
        p->swallow = 0;                         /* stock's press: stock's release (FUNC's REC3 menu
                                                   has no release handler, so ours may never come) */
        return 0;
    }
    p->swallow = 1;
    if (p->timer < 0)
        p->timer = TIMER(12, shp_tick);         /* ~0.1 s */
    switch (p->s) {
    case S_OFF:
        if (stems_state != ST_IDLE || stems_shp_take) {
            TOAST("STEM REC IS BUSY", 0x30);
            break;
        }
        p->tracks = stems_tracks;
        p->fmt = stems_fmt;
        p->pool = stems_fmt_pool;
        p->take = stems_fmt_take;
        p->restore = 1;
        stems_tracks = 0x100;                   /* MAIN alone */
        stems_fmt = p->fmt | 1;                 /* 24 bits */
        stems_fmt_pool = shp_pool;
        stems_fmt_take = shp_take;
        stems_shp_take = 1;
        stems_shp_hold = 1;                     /* armed, but held for the bar */
        stems_action();                         /* ARMED, or no card (it says so) */
        if (stems_state == ST_ARMED) {
            p->s = S_WAIT;
            TOAST(TRANSPORT == 1 ? "SHAMPLE AT NEXT BAR" : "SHAMPLE AT PLAY", 0x30);
        } else {
            stems_shp_hold = 0;
            put_back();                         /* the tick puts STEM REC's names back */
            TOAST("SHAMPLE: NO CARD", 0x30);
        }
        break;
    case S_WAIT:
        stems_action();                         /* ARMED: cancel */
        TOAST("SHAMPLE CANCELLED", 0x30);
        break;
    case S_REC:
        p->s = S_STOP;
        TOAST("SHAMPLE STOPS AT BAR", 0x30);
        break;
    default:
        break;
    }
    return 1;
}
