> Copied with permission from
> [oihv/fire-collector-simulation](https://github.com/oihv/fire-collector-simulation),
> with the full commit history. This is the strategy simulator for our team's robot in
> ROBOTAC 2025. Contributors, as they appear in the history: Nikolas Tan (oihv) and
> Justin. The robot firmware is in
> [robotac_competition-2025-main](https://github.com/nickbryanant/robotac_competition-2025-main).

# ROBOTAC 2025 strategy simulator

A browser simulation of the ROBOTAC 2025 fire-collection task, used to work out
the robot's strategy before trying it on the real robot. The robot has to pick
up 8 flames (4 red, 4 blue) placed randomly on the grid and put them on two
high lookouts so that different colours end up next to each other.

The planner is written in C and compiled to WebAssembly, so the exact same code
also runs on the robot's STM32. The simulator itself is TypeScript + p5.js: it
makes a random layout, asks the planner for a plan, animates the robot doing
it, scores it, and moves on to the next layout.

Live version: https://nickbryanant.github.io/robotac_competition-2025-simulator/

## Results

The planner is tested on every possible starting layout: 450,450 of them (all
the ways to put 4 red and 4 blue flames on the 15 crossings). Each plan is
replayed with the simulator's own movement and scoring rules
(`wasm/test_exhaustive.c`):

- plans that break a rule: 0
- layouts where all 8 flames get placed: all of them
- layouts that reach the best possible score (180): all of them
- average plan: 25.9 moves + 6.1 rotations; longest plan: 45 instructions

## How the planner works

Everything is in `wasm/algo.c`, starting from `pathFind()`.

1. For each lookout the robot collects 4 flames in one of 6 colour orders
   (RRBB, RBRB, RBBR, BBRR, BRBR, BRRB). One order per lookout gives 36
   strategies.
2. The robot stores flames in a stack (last in, first out) and the lookout
   scores slots (0,1) and (2,3) as pairs, so the score of a strategy can be
   worked out from the colour orders alone. Strategies that can't beat the
   best one found so far are skipped.
3. For the rest, BFS finds the shortest path to the next flame of the right
   colour (other flames count as obstacles) and then to a free lookout. The
   path is turned into robot instructions: mecanum moves
   (`movf`/`movb`/`movl`/`movr`), turns (`rotl`/`rotr`/`rotb`), `take` and
   `puth0`-`puth3`.
4. The plan with the highest score wins, then the one with the fewest
   instructions. Only the best plan and the current one are kept in memory
   (192 bytes), which is small enough for the STM32F103C6.

`FLAMES_PER_LOOKOUT` in `wasm/definitions.h` switches to the 3-per-lookout
version (6 flames, best score 120). Both are tested.

## Running it

```bash
npm install
npm run dev            # http://localhost:5173/robotac_competition-2025-simulator/
```

Keys: R = new layout (resets the stats), WASD = drive manually, arrow keys =
rotate, 0-3 = put a flame in that lookout slot.

After changing `wasm/*.c`, rebuild the WebAssembly (needs
[Emscripten](https://emscripten.org)):

```bash
npm run build:wasm     # or build:wasmWin on Windows
```

C tests (needs CMake and a C compiler):

```bash
npm run test:c         # unit tests + the check on all 450,450 layouts, ~15 s
```

`npm run deploy` builds the site and pushes it to the `gh-pages` branch.

## Project layout

- `wasm/algo.c`, `algo.h`: the planner (strategies, scoring, BFS, instructions)
- `wasm/utils.c`, `definitions.h`: queue, stack, shared types and limits
- `wasm/test_*.c`: C tests (`test_replay.h` replays a plan with the simulator's rules)
- `src/sketch.ts`: p5.js setup, drawing, keyboard
- `src/Simulation.ts`: calls the planner through WebAssembly, game loop
- `src/Robot.ts`: robot movement and running instructions
- `src/map.ts`, `Fire.ts`, `Stats.ts`: field, flames, scoring and stats
- `public/wasm/`: compiled planner (`algo.js`, `algo.wasm`)

## Competition rules (ROBOTAC 2025)
### Arena information
Each side have 4200mm x 3200mm size
Surface is paved with 600mm x 600mm x 12mm green crawling mat, and have a white line with a width of 30 mm
There are 15 intersections numbered A, B, C... N, O.

### Goal
There are 8 "fires" randomly scatterred around in the intersections.
Take fires, arrange them in the lookout, so that they make pairs.

### Points
Manual -> 10 on high, 5 on low 
Auto -> 15 on high, 10 on low
each pair x1.5 of the original score
| Working Mode | Description | Score |
| ------------ | ----------- | ----- |
| Manual robot | 1 flame placed on low platform | 5 |
| | 1 flame placed on high platform | 10 |
| | pair flame placed on low platform | (5+5)*1.5 = 15 |
| | pair flame placed on high platform | (10+10)*1.5 = 30 |
| | two flame with same color placed on low platform | 5 + 5 = 10 |
| | two flame with same color placed on high platform | 10 + 10 = 20 |
| Automatic Robot | 1 flame placed on low platform | 10 |
| | 1 flame placed on high platform | 15 |
| | pair flame placed on low platform | (10+10)*1.5 = 30 |
| | pair flame placed on high platform | (15+15)*1.5 = 45 |
| | two flame with same color placed on low platform | 10 + 10 = 20 |
| | two flame with same color placed on high platform | 15 + 15 = 30 |

### Constraint
1 minute for analyzing the fire location
2 minutes for the game.

### Main Pathfinding Algorithm Problem
#### Input
3x5 matrix containing the position of the flames in the grid.
#### Output
Instruction for the robot to find the best path to put all 8 flames into pairs
in the high lookout, so it can achieve the maximum score.
#### Note
- The grid where the robot can move is in a 5x5 grid, while the flames are only
  set to only appear in the 2nd, 3rd, and 4th row.
- Robot starts at coordinate (0, 2) facing downwards.
- High lookout can store up to 4 flames, while low lookout can only store 3 (The
flame width is 70mm, and high lookout width is 400mm, low lookout 300mm)
- The robot will automatically take the ore when moving to the position where
the ore is located
- Set of instructions that the robot can do:
    - Move [direction]: Move to [direction] relative to current position, the
    direction can either be up, down, left, right, as the robot will be using
    mechanum wheel and can move horizontally too.
    - Rotate [left | right | back]: Rotate to [direction] relative to current orientation.
    - Put [index]: Put the ore on the lookout in front of the robot (albeit low
    or high) and put it on the position based on the index.
    For high lookout: between 0 and 4
    For low lookout: between 0 and 3
    Do note that the robot needs to be facing the lookout before proceeding to
    put the flame
    - MoveHalf [left | right]: Move half grid, only applicable on the lowest row
    (where the wall is)
    
    For now that's the instructions that the robot can take. It will be extended
    when needed.

## Robot Specification
Since this is only a simulation, we will have an estimate for the robot speed,
for now we are assuming the robot have these benchmarks:
- Forward speed *1 m/s*
- Backward speed
- Rotation speed
    - 90 Degree
    - 180 Degree
- Fire take
- Fire put
    - For high lookout
    - For low lookout
- Store fire

## Development history

### Fixes in this copy

Checked against the original version with the all-layouts test:

- The planner now goes for the score. It used to pick the plan with the fewest
  moves and ignore the score, so it often put two flames of the same colour
  next to each other. It got the best score on only 35% of layouts (47% with 3
  flames per lookout); now it gets it on all of them, for about 1.5 extra
  instructions on average.
- All 8 flames are placed again. The last upstream change (3 per lookout) was
  an unfinished experiment that left 2 flames on the field; it's kept as a
  setting.
- The simulation can't get stuck anymore. A game used to end only when the
  score reached 100, and with 3 flames per lookout 10% of layouts never got
  there. Now a game ends when the robot finishes its plan.
- The page waits for the WebAssembly to load before calling it. Before, it
  could crash on a slow load.
- It fits on the robot: 2 plan buffers instead of 36 and no `malloc`, so 192
  bytes of stack instead of 9,216. The old version also leaked 100 bytes per
  plan.
- The C tests build and run again (3 of the 4 didn't compile), with `assert`
  on, plus the new all-layouts check.
- Small stuff: R didn't clear flames the robot was holding, the average stats
  were slightly off, the favicon path was wrong, and the WebAssembly is now
  built with `-O2` (38 KB down to 13 KB).

### Algorithm history
1. Initial algorithm, alternating BFS from red, blue, etc.
   Average Moves = >36 (50 win streak)
2. Second improvement, instead of fixed to search red first etc, start by
   searching all the possibilities, and determine the minimum moves it can make.
   Average Moves = <35 (100 win streak)
3. Third improvement, added 16 different permutations, manually typed them down.
   Average moves down to around 32.
4. Fourth improvement, added more permutations (~144, value to be made sure again), added a for loop for the whole thing for better flow and readability.
   Average moves down to 22 moves and 5.5 rotations.
5. Fifth improvement (this copy): pick the strategy by score first, then by
   moves. Best score on every layout, 25.9 moves and 6.1 rotations on average,
   with all 8 flames placed.

## WASM Emscripten notes
To output from printf() to console.log() you must put '\n'. The planner's
debug map print is off by default; compile with `-DDEBUG_PRINT` to turn it on.
