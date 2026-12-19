#pragma once
/*
 * Replays a plan from pathFind() the way the web simulator executes it
 * (src/Robot.ts) and scores it the way the simulator does (src/Stats.ts),
 * counting every instruction the robot could not actually carry out.
 */
#include "algo.h"
#include <string.h>

typedef struct {
  int illegal;        // moves the simulator would refuse or flag
  int placed;         // flames on the lookouts at the end
  int score;          // Stats.calculateScore
  int instructions;   // up to (not including) stop
  int moves, rotations;
  char why[96];       // first problem found
} Replay;

typedef struct {
  int x, y, o;               // o: Right, Bottom, Left, Top (as in Robot.ts)
  int stack[16], n;          // stored flames, last in first out
  int look[MAP_SIZE][4];     // high lookout per column, 4 slots
  int map[MAP_SIZE][MAP_SIZE];
} ReplayBot;

static void replay_fail(Replay *r, const char *why) {
  if (!r->illegal++) strncpy(r->why, why, sizeof r->why - 1);
}

// Robot.normalizeDirection: bot-relative direction -> field direction
static void replay_norm(int o, int *dx, int *dy) {
  int t = *dx;
  switch (o) {
    case Bottom: break;
    case Right:  *dx = *dy;  *dy = -t;  break;
    case Top:    *dx = -*dx; *dy = -*dy; break;
    case Left:   *dx = -*dy; *dy = t;   break;
  }
}

// Robot.dir: move one cell; driving into a flame takes it
static void replay_dir(ReplayBot *b, int dx, int dy, int is_take, Replay *r) {
  replay_norm(b->o, &dx, &dy);
  int nx = b->x + dx, ny = b->y + dy;
  if (nx < 0 || nx >= MAP_SIZE || ny < 0 || ny >= MAP_SIZE) { replay_fail(r, "move off the board"); return; }
  if (b->map[nx][ny] != Empty) {
    if (b->n >= 4) { replay_fail(r, "storage full"); return; }
    int facing = !((b->x < nx && b->o != Right) || (b->x > nx && b->o != Left) ||
                   (b->y < ny && b->o != Bottom) || (b->y > ny && b->o != Top));
    if (!facing) replay_fail(r, "take while not facing the flame");
    if (!is_take) replay_fail(r, "flame taken by a plain move");
    b->stack[b->n++] = b->map[nx][ny];
    b->map[nx][ny] = Empty;
  } else if (is_take) {
    replay_fail(r, "take into an empty cell");
  }
  b->x = nx;
  b->y = ny;
}

// Robot.checkLookoutCollision + putFire
static void replay_put(ReplayBot *b, int slot, Replay *r) {
  if (b->y != MAP_SIZE - 1) replay_fail(r, "put away from the bottom row");
  if (b->o != Bottom) replay_fail(r, "put while not facing the lookout");
  if (b->look[b->x][slot] != Empty) replay_fail(r, "put onto an occupied slot");
  if (b->n == 0) { replay_fail(r, "put with nothing stored"); return; }
  b->look[b->x][slot] = b->stack[--b->n];
}

// Stats.calculateScore: slots (0,1) and (2,3) are pairs
static int replay_score(const ReplayBot *b) {
  int score = 0;
  for (int x = 0; x < MAP_SIZE; x++)
    for (int j = 0; j < 4; j += 2) {
      int a = b->look[x][j], c = b->look[x][j + 1];
      int filled = (a != Empty) + (c != Empty);
      score += (filled == 2 && a != c) ? 45 : 15 * filled;
    }
  return score;
}

// map is column-major, as passed from JavaScript: map[x * MAP_SIZE + y]
static Replay replay_plan(const FlameColor *map, const BotInstruction *plan, int max_len) {
  Replay r;
  memset(&r, 0, sizeof r);
  ReplayBot b;
  memset(&b, 0, sizeof b);
  b.x = 2; b.y = 0; b.o = Bottom;
  for (int x = 0; x < MAP_SIZE; x++)
    for (int y = 0; y < MAP_SIZE; y++)
      b.map[x][y] = map[x * MAP_SIZE + y];

  static const int rot_l[4] = {Top, Right, Bottom, Left};   // indexed by Right..Top
  static const int rot_r[4] = {Bottom, Left, Top, Right};
  static const int rot_b[4] = {Left, Top, Right, Bottom};
  int i = 0;
  for (; i < max_len && plan[i] != stop; i++) {
    switch (plan[i]) {
      case movr: replay_dir(&b, -1, 0, 0, &r); r.moves++; break;
      case movf: replay_dir(&b, 0, 1, 0, &r); r.moves++; break;
      case movl: replay_dir(&b, 1, 0, 0, &r); r.moves++; break;
      case movb: replay_dir(&b, 0, -1, 0, &r); r.moves++; break;
      case take: replay_dir(&b, 0, 1, 1, &r); r.moves++; break;
      case rotl: b.o = rot_l[b.o]; r.rotations++; break;
      case rotr: b.o = rot_r[b.o]; r.rotations++; break;
      case rotb: b.o = rot_b[b.o]; r.rotations++; break;
      case puth0: case puth1: case puth2: case puth3:
        replay_put(&b, plan[i] - puth0, &r); r.moves++; break;
      default: replay_fail(&r, "unknown instruction"); break;
    }
  }
  if (i == max_len) replay_fail(&r, "plan has no stop");
  r.instructions = i;
  for (int x = 0; x < MAP_SIZE; x++)
    for (int k = 0; k < 4; k++)
      r.placed += b.look[x][k] != Empty;
  r.score = replay_score(&b);
  return r;
}
