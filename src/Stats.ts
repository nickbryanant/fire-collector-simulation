import p5 from "p5";
import { map, arenaWidth } from "./sketch";
import { FlameColor } from "./Fire";

export class Stats {
  static readonly #pairHigh: number = 45;   // Two different colours side by side, high lookout
  static readonly #singleHigh: number = 15; // One flame on the high lookout
  // Best possible score: 2 lookouts x 2 mixed pairs. Keep in step with
  // FLAMES_PER_LOOKOUT in wasm/definitions.h (3 flames per lookout -> 120).
  static readonly bestScore: number = 180;

  static #score: number = 0;
  static #moves: number = 0;
  static #rotations: number = 0;

  static #games: number = 0;
  static #bestGames: number = 0;     // Games that reached the best possible score
  static #winstreak: number = 0;     // Consecutive games at the best possible score
  static #totalMoves: number = 0;
  static #totalRotations: number = 0;

  // Per-game counters
  public reset(): void {
    Stats.#moves = 0;
    Stats.#rotations = 0;
    Stats.#score = 0;
  }

  // Everything, including the running totals
  public resetAll(): void {
    this.reset();
    Stats.#games = 0;
    Stats.#bestGames = 0;
    Stats.#winstreak = 0;
    Stats.#totalMoves = 0;
    Stats.#totalRotations = 0;
  }

  // Called when the robot has finished its plan
  public recordGame(): void {
    map.updated = true;
    this.calculateScore();
    Stats.#games++;
    Stats.#totalMoves += Stats.#moves;
    Stats.#totalRotations += Stats.#rotations;
    if (Stats.#score >= Stats.bestScore) {
      Stats.#bestGames++;
      Stats.#winstreak++;
    } else {
      Stats.#winstreak = 0;
    }
  }

  public incrementMoves(): void {
    Stats.#moves++;
  }

  public incrementRotations(): void {
    Stats.#rotations++;
  }

  // Slots (0,1) and (2,3) of each high lookout score as pairs. Must match
  // lookoutScore() in wasm/algo.c, which plans for this scoring.
  private calculateScore(): void {
    if (!map.updated) return;
    Stats.#score = 0;
    let blue: number = 0; // To track number of flame
    let red: number = 0;
    for (let i = 0; i < 5; i++) {
      // Check 2 by 2
      for (let j = 0; j < 2; j++) {
        if (map.getHighLookout(i, j * 2) === FlameColor.Red) red++;
        else if (map.getHighLookout(i, j * 2) === FlameColor.Blue) blue++;
        if (map.getHighLookout(i, j * 2 + 1) === FlameColor.Red) red++;
        else if (map.getHighLookout(i, j * 2 + 1) === FlameColor.Blue) blue++;

        if (red === 1 && blue === 1) Stats.#score += Stats.#pairHigh;
        else if (red || blue) Stats.#score += (red + blue) * Stats.#singleHigh;
        blue = 0, red = 0; // Reset 
      }
    }
    map.updated = false;
  }

  public get score(): number {
    return Stats.#score;
  }

  public show(p: p5): void {
    this.calculateScore();
    const games = Stats.#games;
    const avg = (total: number) => (games ? (total / games).toFixed(2) : "-");
    const x = arenaWidth + 10;
    p.textSize(30);   // Fits the 325 px panel beside the arena
    p.fill("White");
    p.text(`Score: ${Stats.#score} / ${Stats.bestScore}`, x, 400);
    p.text(`Moves: ${Stats.#moves}`, x, 480);
    p.text(`Rotations: ${Stats.#rotations}`, x, 560);
    p.text(`Avg moves: ${avg(Stats.#totalMoves)}`, x, 640);
    p.text(`Avg rotations: ${avg(Stats.#totalRotations)}`, x, 720);
    p.text(`Best score: ${Stats.#bestGames} of ${games}`, x, 800);
    p.text(`Win streak: ${Stats.#winstreak}`, x, 880);
  }
}
