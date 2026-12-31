/* (1.14) LIVE's effects (cuts.h), owned by the effect's worker: after the master bus, before the DJ filter. While one is
 * held the mix is recorded into ECHO's line (ECHO is silent meanwhile: grav_fx.cpp) and read back from it by one head:
 * again from a slice's start, backwards, faster or slower. Where the head jumps, the step in the sound dies away in a few
 * milliseconds instead of clicking. At rest nothing runs: the mix goes by, sample for sample. */
#define CUT_SCALE 8192.0f                /* a sample of 1 in the line (4 before it clips) */
#define CUT_SHORTEST 256u                /* a slice, in samples: 6 ms */
#define CUT_EDGE 8                       /* samples the head stays off what is being written */
#define CUT_TAIL 16u                     /* chunks a jump takes to die away once the key is let go */
enum { HEAD_LIVE, HEAD_READ, HEAD_SILENT };
enum { TURN_AGAIN, TURN_BACK, TURN_SILENT };   /* what the head does at its next turn: the slice again, the last one
                                          * recorded backwards, nothing heard */
static struct {
    int16_t *line;                       /* ECHO's: left and right in turn */
    int32_t size, w, have;               /* its length in frames, the one written next, how many are written */
    int32_t from, at;                    /* where the slice begins, where the head is; */
    float frac, speed, slow;             /* between two frames, its speed, what it loses of that every sample */
    float last[2], gap[2];               /* what was heard last; a jump's step, dying away */
    uint32_t turn, every;                /* samples to the next turn (0: none), and between them */
    uint32_t loop;                       /* LOOP's slice, once it is recorded (nothing is written after it) */
    uint8_t fx, head, what, tail;
} cut;

char grav_cut_mark(uint32_t fx, uint32_t step)
{
    static const char MARK[4][CUT_STEPS + 1u] = {
        "............r.R.............r.RR", "..r...b...r...R...r...b..rg..bRu",
        ".r.b.rR..gb..rR..rub.r.R.gdb.RRb", ".rRb.gRu.RbR.rRR.bRd.RgR.uRb.RRR"};
    return fx == CUT_NONE || fx >= CUT_STOP ? '.' : fx == CUT_LOOP_8 ? 'r' : fx == CUT_LOOP_16 ? 'R' :
           fx == CUT_REV ? 'b' : MARK[fx - CUT_1][step % CUT_STEPS];
}

static void cut_head(uint32_t head, int32_t at, float speed)
{
    cut.head = (uint8_t)head;
    cut.at = at < 0 ? at + cut.size : at;
    cut.frac = cut.slow = 0.0f;
    cut.speed = speed;
}

static uint32_t cut_loop(const grav_cut_t *c)   /* LOOP's slice: an eighth or a sixteenth, as finely as asked */
{
    uint32_t n = c->len * (cut.fx == CUT_LOOP_8 ? 4u : 2u) >> c->fine;
    while (n > (uint32_t)(cut.size - CUT_EDGE))
        n >>= 1;
    return n < CUT_SHORTEST ? CUT_SHORTEST : n;
}

/* an effect's key pressed, another's, or let go */
static __attribute__((noinline)) void cut_begin(const grav_cut_t *c)
{
    const int32_t was = cut.size;
    cut.size = grav_fx_line(&cut.line);
    if (!cut.fx || cut.loop || cut.size != was)
        cut.w = cut.have = 0;
    cut.fx = c->fx;
    cut.tail = CUT_TAIL;
    cut.turn = cut.loop = 0;
    cut_head(HEAD_LIVE, 0, 1.0f);
    if (cut.fx == CUT_LOOP_8 || cut.fx == CUT_LOOP_16) {   /* from here, at once: what sounds repeats in its own time */
        cut.from = cut.w;
        cut.what = TURN_AGAIN;
        cut.every = cut_loop(c);
        cut.turn = cut.every + 1u;
    } else if (cut.fx == CUT_STOP) {         /* two beats to a stop (the line allowing: the head falls half as far behind) */
        const uint32_t n = c->len * 16u >> c->fine, most = 2u * (uint32_t)(cut.size - CUT_EDGE);
        cut_head(HEAD_READ, cut.w, 1.0f);
        cut.slow = 1.0f / (float)(n < most ? n : most);
    }
}

static __attribute__((noinline)) void cut_turn(const grav_cut_t *c)
{
    if (cut.fx == CUT_LOOP_8 || cut.fx == CUT_LOOP_16) {
        if (!cut.loop)
            cut.loop = cut.every;
        cut.every = cut_loop(c);             /* (CUT turned meanwhile) */
        if (cut.every > cut.loop)
            cut.every = cut.loop;
    }
    cut.turn = cut.what == TURN_SILENT ? 0u : cut.every;
    if (cut.what == TURN_AGAIN)
        cut_head(HEAD_READ, cut.from, 1.0f);
    else if (cut.what == TURN_BACK)          /* (just pressed, not enough recorded yet: as it is) */
        cut_head(cut.have < (int32_t)cut.every ? HEAD_LIVE : HEAD_READ, cut.w - 1, -1.0f);
    else
        cut_head(HEAD_SILENT, 0, 1.0f);
}

/* a sixteenth begins: what the effect does with it. 1: the head has jumped */
static __attribute__((noinline)) int cut_step(const grav_cut_t *c)
{
    const char m = grav_cut_mark(cut.fx, c->step);
    const uint32_t fine = c->fine, was = cut.head;
    uint32_t len = c->len, n = 1;
    const int eighths = cut.fx == CUT_REV && !fine;   /* (REV, coarser) */
    if ((cut.fx >= CUT_LOOP_8 && cut.fx != CUT_REV) || (eighths && (c->step & 1u) && cut.turn)) {
        if (!cut.turn || --cut.turn)         /* (LOOP and TAPE STOP go from the moment they were pressed: this sixteenth is */
            return 0;                        /* nothing to them, a sample as any other) */
        cut_turn(c);
        return 1;
    }
    if (eighths)
        len *= 2u;
    cut.turn = 0;
    cut_head(HEAD_LIVE, 0, 1.0f);
    if (m == 'r' || m == 'R') {
        n = (m == 'R' ? 2u : 1u) << fine;
        while (len < n * CUT_SHORTEST)
            n >>= 1;
        cut.from = cut.w;
        cut.what = TURN_AGAIN;
        cut.every = len / n + 1u;            /* (no turn left over at its very end) */
        cut.turn = n > 1u ? cut.every : 0u;
    } else if (m == 'b') {
        if (fine > 1u)
            n = 1u << (fine - 1u);
        while (2u * len > n * (uint32_t)(cut.size - CUT_EDGE))
            n *= 2u;
        cut.what = TURN_BACK;
        cut.every = len / n + 1u;
        cut_turn(c);
    } else if (m == 'u') {                   /* the one before it and its own, in half the time */
        if (cut.have >= (int32_t)len + CUT_EDGE && (int32_t)len + 2 * CUT_EDGE < cut.size)
            cut_head(HEAD_READ, cut.w - (int32_t)len - CUT_EDGE, 2.0f);
    } else if (m == 'd')
        cut_head(HEAD_READ, cut.w, 0.5f);
    else if (m == 'g' && fine) {
        cut.what = TURN_SILENT;
        cut.turn = len >> fine;
    }
    return was != HEAD_LIVE || cut.head != HEAD_LIVE;
}

static inline __attribute__((always_inline)) int16_t cut16(float x)
{
    const int32_t v = (int32_t)(x * CUT_SCALE);
    return (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
}

/* a chunk of the mix; at: the sample in it where a sixteenth begins (outside it: none) */
static PLAT_RAM_CODE __attribute__((noinline)) void cut_run(const grav_cut_t *c, int32_t at, float *l, float *r, uint32_t count)
{
    int jump = 0;
    if (c->fx != cut.fx || (cut.fx && PLAT_FAR(grav_fx_line)(0) != cut.size)) {
        PLAT_FAR(cut_begin)(c);
        jump = 1;
    }
    if (!cut.fx) {
        if (!cut.tail) {
            cut.last[0] = l[count - 1u];
            cut.last[1] = r[count - 1u];
            return;
        }
        cut.tail--;
    }
    for (uint32_t j = 0; j < count; ++j) {
        float x = l[j], y = r[j];
        if (cut.fx) {
            if ((int32_t)j == at)
                jump |= PLAT_FAR(cut_step)(c);
            else if (cut.turn && !--cut.turn) {
                PLAT_FAR(cut_turn)(c);
                jump = 1;
            }
            if (!cut.loop) {
                cut.line[2 * cut.w] = cut16(x);
                cut.line[2 * cut.w + 1] = cut16(y);
                cut.w = cut.w + 1 < cut.size ? cut.w + 1 : 0;
                if (cut.have < cut.size)
                    cut.have++;
            }
            if (cut.head == HEAD_READ) {
                const int16_t *const a = cut.line + 2 * cut.at, *const b = cut.at + 1 < cut.size ? a + 2 : cut.line;
                x = ((float)a[0] + (float)(b[0] - a[0]) * cut.frac) * (1.0f / CUT_SCALE);
                y = ((float)a[1] + (float)(b[1] - a[1]) * cut.frac) * (1.0f / CUT_SCALE);
                cut.frac += cut.speed;
                for (; cut.frac >= 1.0f; cut.frac -= 1.0f)
                    cut.at = cut.at + 1 < cut.size ? cut.at + 1 : 0;
                if (cut.frac < 0.0f) {
                    cut.frac += 1.0f;
                    cut.at = cut.at ? cut.at - 1 : cut.size - 1;
                }
                cut.speed -= cut.slow;
                if (cut.speed <= 0.0f && cut.slow > 0.0f) {   /* (stopped) */
                    cut.head = HEAD_SILENT;
                    cut.last[0] = x;
                    cut.last[1] = y;
                    jump = 2;
                }
            } else if (cut.head == HEAD_SILENT)
                x = y = 0.0f;
        }
        if (jump == 1) {
            cut.gap[0] = cut.last[0] - x;
            cut.gap[1] = cut.last[1] - y;
        }
        jump >>= 1;                          /* (2: from the next sample) */
        cut.gap[0] *= 0.97f;
        cut.gap[1] *= 0.97f;
        l[j] = cut.last[0] = x + cut.gap[0];
        r[j] = cut.last[1] = y + cut.gap[1];
    }
}
