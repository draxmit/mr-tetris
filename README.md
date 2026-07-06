# MR. TETRIS — Console Tetris in C++

> A complete, playable **Tetris**, hand-built in C++ (no game engine, no libraries) as the technical
> qualifier for **New Assistant Recruitment (NAR)** — the competitive selection to become a
> **junior laboratory assistant** at my university. **Solo.**

## The story
Becoming a lab assistant at my university means passing **NAR**, a recruitment gauntlet where candidates
prove they can *build* something real, not just answer quizzes. The data-structures track set a deliberately
open brief: ship a complete, playable game in pure C++ — every mechanic hand-written, running in a terminal.
I built MR. TETRIS: a full Tetris that a stranger can sit down and play, and it's what earned me the role.

## What it does
Falling tetrominoes you rotate and drop into a well; complete a row and it clears and scores. It has piece
preview, collision, rotation, line-clears, a login screen, and a persistent leaderboard — all rendered as
animated, color-coded ASCII in the console.

## How it works — data structures doing real work
```mermaid
flowchart LR
    A[Keyboard input · getch] --> B[Game loop]
    B --> C[Circular linked list<br/>next-piece queue]
    B --> D[Doubly-linked list<br/>block inventory]
    B --> E[Board grid<br/>collision · rotation · line-clear]
    B --> F[Hash table<br/>user leaderboard]
    E --> G[ANSI color render]
```
- **Circular linked list** feeds the endless stream of next pieces.
- **Doubly-linked list** manages the block inventory / hold mechanics.
- **Board grid** drives collision detection, rotation, and line-clear logic with plain array math.
- **Hash table** stores the user leaderboard (login → best score), with password validation on sign-in.

## Standout challenges
- **Real-time feel in a terminal** — non-blocking input and flicker-free redraw with no game engine.
- **Rotation + collision** implemented from first principles on a 2D grid.
- **Making it feel alive** — animation and color within the hard limits of a console UI.

## What it demonstrates
Fluency with core data structures applied to a genuinely interactive system, plus the discipline to ship a
finished, usable program end to end — the exact bar NAR was testing for.

## Run
```bash
g++ mr_tetris.cpp -o mrtetris && ./mrtetris
```
> Note: any username/password entries in the data files are **demo/decoy values**, not real credentials.

`C++` · circular & doubly-linked lists · hash tables · game loop · ANSI rendering

---
Part of the **NAR** qualifier — see also [xytrus](https://github.com/draxmit/xytrus), a Candy Crush-style match-3 game.
