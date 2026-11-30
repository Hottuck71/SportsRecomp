/* Swings for players without a Wii Remote: see gesture.c. */
#ifndef GESTURE_H
#define GESTURE_H
#include "host.h"

/* The sport being played, from the files the game loaded last (disc.c). */
enum { SPORT_MENU, SPORT_TENNIS, SPORT_BASEBALL, SPORT_BOWLING, SPORT_GOLF, SPORT_BOXING };
int disc_sport(void);
const char* sport_name(int sport);

/* What the player holds down this field. */
typedef struct {
    int swing;    /* Space, a gamepad's left bumper: the main swing (forehand, bat, throw, golf swing, right punch) */
    int alt;      /* V, a gamepad's right bumper: a backhand; in Boxing, a left punch */
    int left;     /* F: the Nunchuk's punch, in Boxing */
    int drag;     /* the mouse's middle button: while held, moving the mouse moves the remote */
    int guard;    /* G, a gamepad's d-pad up: in Boxing, both fists up in front of the face */
    int guard_low; /* T, a gamepad's d-pad down: in Boxing, both tilted inward in front of the body */
    float mx, my; /* the mouse, -1 to 1 across the window (y down) */
} GestureKeys;

typedef struct {
    int kind, at;      /* the remote's gesture and its field (0 = idle) */
    int nkind, nat;    /* the Nunchuk's */
    int held;          /* fields the swing key has been held, for Bowling's and Golf's backswing */
    float top;         /* Golf: the angle at the top of the backswing */
    int back_end;      /* Bowling and Golf: the field the backswing ended on */
    int ready;         /* Bowling: the field the swing started on, after B was held at the chest */
    GestureKeys last;
    float vx, vy;      /* the mouse's speed last field */
    int mouse_known;
} Gesture;

typedef struct {
    float remote[3];  /* acceleration to add, in g, in the accelerometer's axes: +x left, +y tip to base, +z up */
    float nunchuk[3]; /* the same for the Nunchuk */
    u32 hold;         /* Wii Remote buttons the gesture holds down (Bowling holds B through its swing) */
    u32 drop;         /* buttons it lets go of (Bowling lets go of B to release the ball) */
} GestureOut;

/* Once a field: advances one player's gesture from what they hold, for the sport being played. */
void gesture_step(Gesture* g, const GestureKeys* in, int sport, GestureOut* out);

#endif
