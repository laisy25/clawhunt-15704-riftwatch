# RIFTWATCH / 裂隙守望 — bid-stage rule-kernel prototype

This repository is the **verification slice for a complete Unreal Engine
5.4.4 tower-defense task package** (expert difficulty, one complete
playable/verifiable game task). It is **not** the final Unreal project.

It contains an integer-only, deterministic C++17 rule kernel, an executable
389-check test suite and a scripted 20-wave playthrough. That lets the
rules, economy, wave flow and win/loss conditions be checked before the
Unreal presentation and input layer are built.

## What is here

- `src/rift_core.h`, `src/rift_core.cpp` — fixed-20 Hz rules: 16×10 grid,
  29-cell fixed path, four three-level towers, four enemy types, 20 waves,
  five Bosses, economy, target modes, armor, slow, splash, chain lightning,
  deterministic state hash.
- `tests/tests.cpp` — 20 named test groups, **389 checks**, including a
  complete no-tower 20-wave flow and a full-hash replay check.
- `tests/bot.cpp` — deterministic scripted player that spends credits
  through the public command API and starts each wave.
- `bin/rift_tests.exe`, `bin/rift_bot.exe` — self-contained Windows x64
  executables (statically linked; no MinGW DLLs).
- `RULES.md` — locked numbers, map, tower/enemy tables, wave table,
  tick order, commands and controls.
- `PLAN.md` — post-award Unreal package plan, acceptance mapping and
  schedule.
- `AGENT_PLAY_RUBRIC.md` — draft UI-agent play plan: setup, controls, goals,
  hard validity gates and a 100-point scoring rubric.
- `SOURCE.md` — authorship, origins, licences, actual verification and
  explicit limits.
- `THIRD_PARTY_NOTICES.md` and `licenses/` — the GCC runtime licence notice
  and texts for the statically linked MinGW-w64 runtime; Unreal Engine is
  not included.
- `evidence/` — actual compiler output, test output, bot output and
  environment record; checksums are in `SHA256SUMS` at the repository root.

## Verified on the authoring machine (Windows 11 x64)

```
g++ (x86_64-posix-seh-rev0, Built by MinGW-W64 project) 8.1.0
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -static-libgcc -static-libstdc++ -I src tests/tests.cpp src/rift_core.cpp -o bin/rift_tests.exe
.\bin\rift_tests.exe
# RESULT: 389 passed, 0 failed, 389 total
# GROUPS: 20; exit code 0

g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static -static-libgcc -static-libstdc++ -I src tests/bot.cpp src/rift_core.cpp -o bin/rift_bot.exe
.\bin\rift_bot.exe
# FINAL outcome=WON wave=20 tick=6228 lives=20 credits=5408 kills=414 leaks=0 towers=10
# exit code 0
```

Logs: `evidence/compile_tests.txt`, `evidence/native_tests.txt`,
`evidence/compile_bot.txt`, `evidence/native_bot.txt`. No compiler
diagnostics were produced with the flags above.

## What is deliberately not here yet

- No `.uproject`, Unreal module, GameMode, HUD, input layer, starter,
  reference UE project, packaged Win64 build or screenshots. Those are
  post-award work described in `PLAN.md`.
- The Agent play rubric is a **draft** for the future UI layer; no UI
  agent has run it and no rubric score exists yet.
- **No claim of Unreal compilation, PIE or packaged-runtime verification.**
  The authoring machine has no Unreal Engine installation. That
  verification is planned after award and will be reported honestly; the
  current Unreal layer does not exist yet.
- The scripted player is a rule-level regression player, not a human
  playtest. It does not exercise a presentation layer.

## Design in one paragraph

A 16×10 fixed-path board with 132 buildable cells and 28 path cells. The
player starts with 240 credits and 20 lives, picks among Ballista, Mortar,
Frost and Arc (three levels each, fixed target priorities First /
Strongest / Nearest), and clears 20 waves totalling 414 enemies — including
five Bosses at waves 10, 15, 19 and 20 (two). Physical damage is reduced by
armor; Arc ignores armor; Mortar splashes at the target's launch point;
Frost slows and Bosses resist 50%; Ballista is single-target. Wave-clear
bonus is `25 + 4×wave`, selling returns 70% of spent credits, and every
wave waits for the player to start it. The simulation has no RNG, no
clock reads, no floating point and no frame-time dependence: one integer
tick stream completely determines the run. The Unreal layer will render
only engine primitives plus labels, with no imported art, audio or fonts.
