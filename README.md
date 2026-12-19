> **About this copy.** Copied with permission from
> [oihv/fire-collector-simulation](https://github.com/oihv/fire-collector-simulation),
> with its full commit history. Strategy simulator for our team's robot in ROBOTAC 2025.
> Contributors, as they appear in the history: Nikolas Tan (oihv) and Justin. The robot
> firmware is in [fire-collector-bot](https://github.com/nickbryanant/fire-collector-bot).

# Fire Collector Simulation

A browser simulation of the ROBOTAC 2025 fire-collection task, built to design
and test the robot's strategy before running it on the real robot. The robot
has to pick up 8 randomly placed flames (4 red, 4 blue) and arrange them on two
high lookouts so that different colours sit side by side.

The planner is written in C and compiled to WebAssembly, so the same code can
run on the robot's STM32. The simulator is TypeScript with p5.js: it generates
a random layout, asks the planner for a plan, animates the robot carrying it
out, scores the result, and moves on to the next layout.

**Live:** https://nickbryanant.github.io/fire-collector-simulation/

## Results

Checked against **every** legal starting layout: 450,450 of them, being every way
to put 4 red and 4 blue flames on the 15 intersections. Each plan is replayed
under the simulator's own movement and scoring rules (`wasm/test_exhaustive.c`):

| | |
|---|---|
| Layouts where the plan breaks a rule | **0** |
| Layouts where all 8 flames are placed | **all of them** |
| Layouts reaching the best possible score (180) | **all of them** |
| Average plan | 25.9 moves + 6.1 rotations |
| Longest plan | 45 instructions |

## How the planner works

`wasm/algo.c`, entry point `pathFind()`:

1. **Strategies.** For each lookout, the robot collects 4 flames in one of 6
   colour orders (RRBB, RBRB, RBBR, BBRR, BRBR, BRRB). Every pair of orders
   (one per lookout) is a strategy, giving 36 strategies.
2. **Score first.** The robot stores flames in a stack, so they come back out
   last in, first out, and the lookout scores slots (0,1) and (2,3) as pairs.
   `lookoutScore()` works out each strategy's score from the colour orders
   alone, so strategies that can't beat the best found so far are skipped
   without being simulated.
3. **Shortest route.** For the remaining strategies, breadth-first search finds
   the shortest path to each next flame of the needed colour, treating other
   flames as obstacles, then to a free lookout. The path becomes robot
   instructions: mecanum moves (`movf`/`movb`/`movl`/`movr`), turns
   (`rotl`/`rotr`/`rotb`), `take` and `puth0`–`puth3`.
4. **Pick the winner.** Highest score, then fewest instructions. Only the best
   plan and the one being tried are kept in memory (192 bytes), small enough
   for the robot's STM32F103C6.

`FLAMES_PER_LOOKOUT` in `wasm/definitions.h` switches to the 3-per-lookout
strategy (6 flames placed, best score 120). Both settings are tested.

## Running it

```bash
npm install
npm run dev            # http://localhost:5173/fire-collector-simulation/
```

Keys: **R** new layout (resets statistics), **WASD** drive manually, arrow keys
rotate, **0**–**3** put a flame in that lookout slot.

Rebuild the WebAssembly after changing `wasm/*.c` (needs
[Emscripten](https://emscripten.org)):

```bash
npm run build:wasm     # or build:wasmWin on Windows
```

Run the C tests (needs CMake and a C compiler):

```bash
npm run test:c         # unit tests + the 450,450-layout exhaustive check, ~15 s
```

Deploy to GitHub Pages: `npm run deploy` (builds and pushes `dist/` to the
`gh-pages` branch).

## Project layout

| Path | |
|---|---|
| `wasm/algo.c`, `algo.h` | planner: strategies, scoring, BFS, instruction generation |
| `wasm/utils.c`, `definitions.h` | queue, stack, shared types and limits |
| `wasm/test_*.c` | C tests; `test_replay.h` replays a plan under the simulator's rules |
| `src/sketch.ts` | p5.js setup, drawing, keyboard |
| `src/Simulation.ts` | runs the planner through WebAssembly, game loop |
| `src/Robot.ts` | robot movement and instruction execution |
| `src/map.ts`, `Fire.ts`, `Stats.ts` | field, flames, scoring and statistics |
| `public/wasm/` | compiled planner (`algo.js`, `algo.wasm`) |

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

Checked against the original with the exhaustive test:

- **The planner now aims for the score.** It used to pick the plan with the
  fewest moves and ignore the score, so it often put same-colour flames side
  by side. It reached the best score on only 35% of layouts (47% with 3 flames
  per lookout); it now reaches it on all of them, for about 1.5 extra
  instructions on average.
- **All 8 flames are placed again.** The last change upstream (3 per lookout)
  was an unfinished experiment that left 2 flames on the field. It's kept as a
  setting.
- **The simulation can't stall.** A game used to end only once the score
  reached 100; with 3 flames per lookout, 10% of layouts never got there and
  the simulation froze. A game now ends when the robot finishes its plan.
- **Startup race fixed.** The sketch now waits for the WebAssembly runtime
  before calling it. It used to call it straight away, which could abort the
  page on a slow load.
- **Fits on the robot.** Only two plan buffers instead of 36, and no `malloc`:
  the plan buffers went from 9,216 bytes of stack to 192. The old version also
  leaked 100 bytes per plan.
- **Tests run.** 3 of the 4 C tests no longer compiled. They now build, run with
  `assert` enabled, and are joined by the exhaustive check. Each test was
  checked to fail on deliberately broken code.
- **Smaller fixes:** reset (R) cleared everything except the flames still
  held by the robot; average statistics counted games approximately; the
  favicon path was wrong; the WebAssembly is now built with `-O2` (38 KB down
  to 13 KB).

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
5. Fifth improvement (this copy): choose the strategy by score first, then by
   moves. Best score on every layout; average 25.9 moves and 6.1 rotations
   with all 8 flames placed.

## WASM Emscripten notes
To output from printf() to console.log() you must put '\n'. The planner's
debug map print is off by default; compile with `-DDEBUG_PRINT` to turn it on.
