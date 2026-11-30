/* Swings for players without a Wii Remote: the keyboard, the mouse, and gamepads without motion sensors.

   Wii Sports reads every swing from the remote's accelerometer, and each sport wants its own motion: an arm swung
   like a pendulum with B held and let go for Bowling, a club's backswing and downswing for Golf, a racket or bat
   swung round the body, a punch. A key or button press here plays the motion that sport wants: the arm is moved
   along an arc, field by field, and the remote reads what a real one held in that hand would (gravity in the
   remote's own frame, plus the arc's centripetal and tangential acceleration). The stand-in remote adds that to
   its resting reading (fake_remote.c). The sport is the one whose sounds the game loaded last (disc.c).

     Space / left bumper   the main swing: forehand, bat, pitch, bowl, golf swing, right punch (serving in Tennis,
                           the first press tosses the ball and the next one hits it)
     V / right bumper      a backhand; in Boxing a left punch
     F                     a left punch (the Nunchuk) in Boxing
     G / d-pad up          in Boxing, guard the face: both fists up (the remote and Nunchuk upright)
     T / d-pad down        in Boxing, guard the body: both tilted inward in front of it
     A and D               lean the remote and Nunchuk left and right: in Boxing, a dodge
     middle mouse button   held, the mouse becomes the remote: flick it the way you'd swing

   Bowling: press Space to raise the remote with B held (the bowler steps up); let go to swing, and B is let go at
   the bottom, as a bowler lets go of the ball (A and D twist the remote for spin). A tap waits for the bowler.
   Golf: hold Space for the backswing (longer is a harder shot), let go to swing through; A is held for the whole
   swing, as the game asks ("hold down A to swing"). V swings the same way without A: a practice swing.

   Everything is counted in video fields from what the player holds, so online every PC makes the same motion from
   the same inputs (net.c sends the result, not the keys).

   The models below work in the remote's own axes with +x its left side, +y its tip and +z out of its face (the
   buttons): at rest, face up and level, (0, 0, +1 g); tip up, (0, +1 g, 0). The accelerometer's y axis runs the other
   way, out of the remote's base (so tip up it reads -1 g), which put_motion turns round. Measured in Golf: the golfer
   addresses the ball with the tip down only so; with the model's +y the game read the club as raised. */
#include <math.h>
#include <string.h>
#include "gesture.h"

#define BTN_A 0x0008u
#define BTN_B 0x0004u
#define PI 3.14159265f
#define DT (1.0f / 60.0f)
#define GRAVITY 9.81f

enum { NONE, FORE, BACK, BAT, BOWL, GOLF, GOLF_PRACTICE, PUNCH, PITCH };

static const char* const kSports[] = {"menu", "Tennis", "Baseball", "Bowling", "Golf", "Boxing"};
const char* sport_name(int sport) { return sport >= 0 && sport <= SPORT_BOXING ? kSports[sport] : "?"; }

typedef struct {
    float x, y, z;
} V3;

/* Eases from a to b over n fields, still at both ends. */
static float ease(float a, float b, float t, float n) {
    if (t <= 0) return a;
    if (t >= n) return b;
    return a + (b - a) * (0.5f - 0.5f * cosf(PI * t / n));
}

/* ---- Arcs: an angle over time, and what a remote on the end of an arm of length len reads ---- */

/* An arm swinging in a vertical plane, like a bowler's: angle 0 hangs straight down, positive is forward. The remote
   lies along the forearm in the fist, tip out from the shoulder and face (the thumb's side) forward. Reading: along
   the tip, the centripetal pull back towards the shoulder and gravity's share (-1 g hanging, tip down); out of the
   face, the tangential acceleration and gravity's share. */
static V3 pendulum_forward(float angle, float speed, float accel, float len) {
    V3 r = {0, -len * speed * speed / GRAVITY - cosf(angle), len * accel / GRAVITY + sinf(angle)};
    return r;
}

/* A club swinging in the plane in front of the player: angle 0 points the club (the remote's tip) straight down at
   the ball, negative is the backswing, positive the follow-through. The face looks away from the player. Reading:
   along the tip, the centripetal pull back towards the hands (negative) and gravity's share; across, the tangential
   acceleration and gravity's share. */
static V3 club(float angle, float speed, float accel, float len, float side) {
    V3 r = {side * (len * accel / GRAVITY + sinf(angle)), -len * speed * speed / GRAVITY - cosf(angle), 0};
    return r;
}

/* A bat swung round the body: the centripetal pull out of the remote's side, gravity along its length, and the
   tangential acceleration out of its face (face = -1 the other way round). Measured in Baseball: a swing meets the
   pitch (fouls and strikes in testing). */
static V3 round_body(float speed, float accel, float len, float face) {
    V3 r = {len * speed * speed / GRAVITY, -1.0f, face * len * accel / GRAVITY};
    return r;
}

/* A racket swung round the body, held as a racket's handle is: the arc's radius runs along the remote, so the
   centripetal pull is along its length, towards its base (the model's -y); the racket's speeding up and slowing
   down is across it, out of its side (side +1 or -1: forehand or backhand); gravity stays on its face (face up).
   Tennis starts a swing when the pull along the length passes 1.075 g (0x8024BE00: the swing lasts while it stays
   above, give or take ten samples) and reads the turn of the side/face reading for the swing's side and spin; a
   model with the pull out of the side never started one. */
static V3 racket(float speed, float accel, float len, float side) {
    V3 r = {side * len * accel / GRAVITY, -len * speed * speed / GRAVITY, 1.0f};
    return r;
}

/* Angle, speed and acceleration at field t of a path given as a function, by differences over a field. */
typedef float (*Path)(const Gesture* g, float t);
static void sample(const Gesture* g, Path path, float t, float* a, float* v, float* acc) {
    float a0 = path(g, t - 1), a1 = path(g, t), a2 = path(g, t + 1);
    *a = a1;
    *v = (a2 - a0) / (2 * DT);
    *acc = (a2 - 2 * a1 + a0) / (DT * DT);
}

/* ---- Bowling: hold B, swing back, swing forward, let go at the bottom ---- */
#define BOWL_READY 280.0f   /* B held with the remote raised: the bowler steps up and the camera moves behind (at least) */
#define BOWL_BACK 50.0f     /* from the chest down and back */
#define BOWL_FORWARD 40.0f  /* forward and up to the follow-through */
#define BOWL_LEN 0.65f
#define BOWL_BACK_ANGLE (-1.25f)
#define BOWL_RAISED 3.0f    /* the remote upright in front of the chest: "raise the Wii Remote and hold B" */
#define BOWL_TWIST 0.4f     /* the remote turned this far about its tip for a straight ball (measured: 0 hooks into the
                               left gutter, +0.5 rad knocked 8 pins down); A and D twist it further for spin */
#define BOWL_END_ANGLE 1.1f

/* g->ready: the field the swing starts on (the key let go, and B held long enough); 0 while still at the chest. */
static float bowl_path(const Gesture* g, float t) {
    if (!g->ready || t < g->ready) return BOWL_RAISED; /* at the chest, B held */
    if (!g->back_end || t < g->back_end) return ease(BOWL_RAISED, BOWL_BACK_ANGLE, t - g->ready, BOWL_BACK);
    return ease(BOWL_BACK_ANGLE, BOWL_END_ANGLE, t - g->back_end, BOWL_FORWARD);
}

/* ---- Golf: the club down at the ball, back while held, then through ---- */
#define GOLF_ADDRESS 45.0f /* A held and the club down: the golfer steps up to the ball */
#define GOLF_BACK_MAX 50.0f
/* The backswing's top when held the longest. The game's power gauge grows with the downswing's speed (about with the
   top angle to the power 1.8, measured): 0.38 rad read 22%, 0.79 rad 81%, and 1.5 rad maxed it out (a slice); with
   0.85 at most, holds of 65, 75, 85 and 95 fields read 8%, 39%, 72% and 79%. So the longest hold comes just short of
   full power, and a shorter one is a gentler shot. */
#define GOLF_TOP_MAX 0.93f
#define GOLF_DOWN 20.0f
#define GOLF_LEN 0.6f

static float golf_path(const Gesture* g, float t) {
    if (t < GOLF_ADDRESS) return 0;
    if (!g->back_end || t < g->back_end) return ease(0.0f, -GOLF_TOP_MAX, t - GOLF_ADDRESS, GOLF_BACK_MAX); /* up as long as held */
    return ease(g->top, -0.9f * g->top, t - g->back_end, GOLF_DOWN); /* through to as high again: a higher
                                                                          backswing is a faster, harder swing */
}

/* ---- Rackets and bats: round the body ---- */
#define SWING_FIELDS 16.0f
#define SWING_LEN 0.7f    /* a bat */
#define RACKET_LEN 0.15f  /* about 4 g of pull and 3 g across at the swing's fastest */
/* Serving, Tennis tosses the ball on a push out of the remote's face (about 2 g; pushes along or across the remote
   don't), and the ball is hit by a swing while it's up. So each racket swing starts with that flick, up and back as a
   player draws the racket back: when serving, the first swing tosses and the next one hits. */
#define TOSS_FIELDS 6.0f
#define TOSS_FLICK 2.5f
static float swing_path(const Gesture* g, float t) {
    (void)g;
    return ease(-1.4f, 1.4f, t, SWING_FIELDS);
}

/* ---- Punches: straight out and back ---- */
#define PUNCH_FIELDS 12.0f
static float punch_reach(float t) { return t < PUNCH_FIELDS / 2 ? ease(0, 0.45f, t, PUNCH_FIELDS / 2) : ease(0.45f, 0, t - PUNCH_FIELDS / 2, PUNCH_FIELDS / 2); }

static void start(Gesture* g, int kind) {
    g->kind = kind;
    g->at = 1;
    g->back_end = 0;
    g->ready = 0;
    g->top = 0;
}

/* The remote turned by angle about its own tip (its left side rising for a positive angle). */
static V3 twist(V3 r, float angle) {
    V3 o = {r.x * cosf(angle) + r.z * sinf(angle), r.y, -r.x * sinf(angle) + r.z * cosf(angle)};
    return o;
}

/* The resting reading the stand-in remote gives on its own: face up and level. Gestures return the difference, in
   the accelerometer's axes (its y runs from the tip to the base). */
static void put_motion(float out[3], V3 r) {
    out[0] = r.x;
    out[1] = -r.y;
    out[2] = r.z - 1.0f;
}

void gesture_step(Gesture* g, const GestureKeys* in, int sport, GestureOut* out) {
    memset(out, 0, sizeof *out);
    int swing_pressed = in->swing && !g->last.swing, alt_pressed = in->alt && !g->last.alt;
    int left_pressed = in->left && !g->last.left;
    int held = in->swing || in->alt;

    if (!g->kind) {
        if (sport == SPORT_BOWLING && (swing_pressed || alt_pressed)) start(g, BOWL);
        else if (sport == SPORT_GOLF && swing_pressed) start(g, GOLF);
        else if (sport == SPORT_GOLF && alt_pressed) start(g, GOLF_PRACTICE);
        else if (sport == SPORT_BOXING && swing_pressed) start(g, PUNCH);
        else if (sport == SPORT_BASEBALL && swing_pressed) start(g, BAT);
        else if (swing_pressed) start(g, FORE);
        else if (alt_pressed && sport != SPORT_BOXING) start(g, BACK);
    }
    if (!g->nkind && sport == SPORT_BOXING && (alt_pressed || left_pressed)) {
        g->nkind = PUNCH;
        g->nat = 1;
    }

    if (g->kind) {
        float t = (float)(g->at - 1), a, v, acc;
        int done = 0;
        switch (g->kind) {
        case BOWL: {
            /* "Raise the Wii Remote and hold B": upright with B held while the key is (and at least while the
               bowler steps up and the camera moves behind, a little under five seconds); then down, back and
               forward, B held throughout and let go as the arm passes straight down, where it's fastest. B has to
               stay held from the raise to the throw: let go in between, the game waits for the raise again. */
            if (!g->ready && t >= BOWL_READY && !held) g->ready = (int)t;           /* let go of the key: swing */
            if (g->ready && !g->back_end && t >= g->ready + BOWL_BACK) g->back_end = (int)t; /* straight on forward */
            sample(g, bowl_path, t, &a, &v, &acc);
            put_motion(out->remote, twist(pendulum_forward(a, v, acc, BOWL_LEN), BOWL_TWIST));
            int released = g->back_end && t > g->back_end && a > 0.05f;
            if (released) out->drop = BTN_B;
            else out->hold = BTN_B;
            done = g->back_end && t >= g->back_end + BOWL_FORWARD + 12;
            break;
        }
        case GOLF:
        case GOLF_PRACTICE: {
            if (!g->back_end && t >= GOLF_ADDRESS + 6 && (!held || t >= GOLF_ADDRESS + GOLF_BACK_MAX)) {
                g->top = golf_path(g, t); /* the top of the backswing: where the club is as the key is let go */
                g->back_end = (int)t;
            }
            sample(g, golf_path, t, &a, &v, &acc);
            put_motion(out->remote, club(a, v, acc, GOLF_LEN, 1.0f));
            if (g->kind == GOLF) out->hold = BTN_A; /* a real stroke: A held from the address to the follow-through */
            done = g->back_end && t >= g->back_end + GOLF_DOWN + 20;
            break;
        }
        case BAT: {
            sample(g, swing_path, t, &a, &v, &acc);
            put_motion(out->remote, round_body(v, acc, SWING_LEN, 1.0f));
            done = t >= SWING_FIELDS + 2;
            break;
        }
        case FORE:
        case BACK: {
            sample(g, swing_path, t, &a, &v, &acc);
            V3 r = racket(v, acc, RACKET_LEN, g->kind == BACK ? -1.0f : 1.0f);
            if (t < TOSS_FIELDS) r.z += TOSS_FLICK * sinf(PI * (t + 0.5f) / TOSS_FIELDS);
            put_motion(out->remote, r);
            done = t >= SWING_FIELDS + 2;
            break;
        }
        case PUNCH: {
            float x0 = punch_reach(t - 1), x1 = punch_reach(t), x2 = punch_reach(t + 1);
            float push = (x2 - 2 * x1 + x0) / (DT * DT) / GRAVITY;
            V3 r = {0, 1.0f, push}; /* fist up, tip up; the punch goes out of the face */
            put_motion(out->remote, r);
            done = t >= PUNCH_FIELDS + 2;
            break;
        }
        default:
            done = 1;
        }
        if (done) g->kind = 0;
        else g->at++;
    }
    if (sport == SPORT_BOXING && (in->guard || in->guard_low)) {
        /* Guards, measured in the tutorial: both upright (each reading -1 g along its length) raised both gloves in
           front of the face; both tilted towards each other brought them together in front of the body. A punch
           still goes out from the guard. */
        V3 r = in->guard ? (V3){0, 1.0f, 0} : (V3){-0.7f, 0.7f, 0};
        V3 n = in->guard ? (V3){0, 1.0f, 0} : (V3){0.7f, 0.7f, 0};
        if (!g->kind) put_motion(out->remote, r);
        if (!g->nkind) put_motion(out->nunchuk, n);
    }
    if (g->nkind) {
        float t = (float)(g->nat - 1);
        float x0 = punch_reach(t - 1), x1 = punch_reach(t), x2 = punch_reach(t + 1);
        V3 r = {0, 1.0f, (x2 - 2 * x1 + x0) / (DT * DT) / GRAVITY};
        put_motion(out->nunchuk, r);
        if (t >= PUNCH_FIELDS + 2) g->nkind = 0;
        else g->nat++;
    }

    /* The mouse with its middle button held: the remote follows the hand. Its acceleration is the change in the
       mouse's speed; a flick of half the window in a tenth of a second is a firm swing. */
    if (in->drag) {
        float vx = in->mx - g->last.mx, vy = in->my - g->last.my;
        if (g->mouse_known) {
            float k = 14.0f;
            out->remote[0] += -(vx - g->vx) * k; /* the window's right is the remote's -x */
            out->remote[2] += -(vy - g->vy) * k; /* and its down is the remote's -z */
            out->remote[1] -= (fabsf(vx) + fabsf(vy)) * 4.0f; /* a swing also carries the remote out, tip first */
        }
        g->vx = vx;
        g->vy = vy;
        g->mouse_known = 1;
    } else {
        g->mouse_known = 0;
        g->vx = g->vy = 0;
    }
    g->last = *in;
}
