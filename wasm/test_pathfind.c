/* pathFind() on hand-made layouts: every plan must be carried out by the
 * simulator without a single refused or flagged instruction, place every
 * flame, and reach the best possible score. */
#include "algo.h"
#include "test_replay.h"
#include "utils.h"
#include <assert.h>
#include <stdio.h>

#define BEST_SCORE (FLAMES_PER_LOOKOUT == 4 ? 180 : 120)

// Rows are written top to bottom as they look on the field (y = 0..4).
static void check(const char *name, const int rows[MAP_SIZE][MAP_SIZE]) {
  FlameColor map[MAP_SIZE * MAP_SIZE];
  for (int x = 0; x < MAP_SIZE; x++)
    for (int y = 0; y < MAP_SIZE; y++)
      map[x * MAP_SIZE + y] = (FlameColor)rows[y][x];

  BotInstruction plan[MAX_INSTRUCTIONS + 1];
  pathFind(plan, map);
  Replay r = replay_plan(map, plan, MAX_INSTRUCTIONS + 1);

  printf("%-12s %2d instructions (%2d moves, %d rotations), %d placed, score %d%s%s\n",
         name, r.instructions, r.moves, r.rotations, r.placed, r.score,
         r.illegal ? "  PROBLEM: " : "", r.illegal ? r.why : "");
  assert(r.illegal == 0);
  assert(r.placed == 2 * FLAMES_PER_LOOKOUT);
  assert(r.score == BEST_SCORE);
}

int main(void) {
  // 1 = blue, 2 = red. Layouts from the team's original tests.
  const int a[5][5] = {{0, 0, 0, 0, 0}, {0, 2, 2, 0, 2}, {1, 2, 0, 0, 1}, {1, 0, 0, 1, 0}, {0, 0, 0, 0, 0}};
  const int b[5][5] = {{0, 0, 0, 0, 0}, {2, 1, 0, 0, 0}, {2, 1, 0, 2, 1}, {0, 2, 1, 0, 0}, {0, 0, 0, 0, 0}};
  const int c[5][5] = {{0, 0, 0, 0, 0}, {0, 0, 2, 0, 1}, {2, 2, 0, 0, 2}, {0, 0, 1, 1, 1}, {0, 0, 0, 0, 0}};
  const int d[5][5] = {{0, 0, 0, 0, 0}, {1, 2, 0, 1, 1}, {0, 0, 0, 1, 2}, {2, 0, 2, 0, 0}, {0, 0, 0, 0, 0}};
  const int e[5][5] = {{0, 0, 0, 0, 0}, {2, 1, 2, 0, 1}, {1, 1, 0, 0, 0}, {0, 2, 2, 0, 0}, {0, 0, 0, 0, 0}};
  // Hard cases: a colour walled in behind the other, and everything on one side.
  const int walled[5][5] = {{0, 0, 0, 0, 0}, {2, 2, 2, 2, 0}, {1, 1, 1, 1, 0}, {0, 0, 0, 0, 0}, {0, 0, 0, 0, 0}};
  const int corner[5][5] = {{0, 0, 0, 0, 0}, {0, 0, 1, 2, 1}, {0, 0, 2, 1, 2}, {0, 0, 0, 1, 2}, {0, 0, 0, 0, 0}};
  check("team map 1", a);
  check("team map 2", b);
  check("team map 3", c);
  check("team map 4", d);
  check("team map 5", e);
  check("walled in", walled);
  check("one corner", corner);
  printf("PathFind tests passed\n");
  return 0;
}
