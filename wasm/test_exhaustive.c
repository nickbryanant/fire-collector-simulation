/* Every legal starting layout -- 8 flames, 4 blue and 4 red, on the 15
 * intersections in rows 1-3 (450,450 layouts) -- through pathFind(), replayed
 * the way the web simulator executes and scores it. */
#include "algo.h"
#include "test_replay.h"
#include <assert.h>
#include <stdio.h>

#define BEST_SCORE (FLAMES_PER_LOOKOUT == 4 ? 180 : 120)
extern int algo_longest_trial;

int main(void) {
  int cells[15], nc = 0;
  for (int x = 0; x < MAP_SIZE; x++)
    for (int y = 1; y <= 3; y++)
      cells[nc++] = x * MAP_SIZE + y;

  long layouts = 0, problems = 0, not_best = 0, moves = 0, rotations = 0;
  int longest = 0;
  for (int m = 0; m < (1 << 15); m++) {
    if (__builtin_popcount(m) != 8) continue;
    int at[8], k = 0;
    for (int c = 0; c < 15; c++)
      if (m >> c & 1) at[k++] = cells[c];
    for (int colours = 0; colours < 256; colours++) {
      if (__builtin_popcount(colours) != 4) continue;
      FlameColor map[MAP_SIZE * MAP_SIZE] = {Empty};
      for (int j = 0; j < 8; j++)
        map[at[j]] = (colours >> j & 1) ? Blue : Red;

      BotInstruction plan[MAX_INSTRUCTIONS + 1];
      pathFind(plan, map);
      Replay r = replay_plan(map, plan, MAX_INSTRUCTIONS + 1);
      layouts++;
      if (r.illegal || r.placed != 2 * FLAMES_PER_LOOKOUT) {
        if (!problems++) printf("first problem (layout %ld): %s\n", layouts, r.why);
      }
      if (r.score != BEST_SCORE) not_best++;
      moves += r.moves;
      rotations += r.rotations;
      if (r.instructions > longest) longest = r.instructions;
    }
  }
  printf("%d flames per lookout: %ld layouts, %ld with problems, %ld below the best score (%d)\n",
         FLAMES_PER_LOOKOUT, layouts, problems, not_best, BEST_SCORE);
  printf("average %.2f moves + %.2f rotations; longest plan %d; longest trial %d of %d\n",
         (double)moves / layouts, (double)rotations / layouts, longest, algo_longest_trial,
         MAX_INSTRUCTIONS);
  fflush(stdout);  /* show the numbers even if an assert below fails */
  assert(layouts == 450450);
  assert(problems == 0);
  assert(not_best == 0);
  assert(algo_longest_trial < MAX_INSTRUCTIONS);
  printf("Exhaustive test passed\n");
  return 0;
}
