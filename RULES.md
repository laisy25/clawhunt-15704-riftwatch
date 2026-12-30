# RIFTWATCH / 裂隙守望 — locked rules (v1.0, prototype)

Everything below is enforced by `src/rift_core.cpp`. The simulation is
integer-only at a fixed **20 Hz** (1 tick = 50 ms). There is no RNG, clock
read, floating point or frame-rate dependence. One cell is 1000 logical
units; a complete run is a pure function of the command/tick stream.

## 1. Map and path

A 16 × 10 grid. The path enters from the left at row 4, snakes across the
board and exits at the right at row 2. `#` is path, `.` is buildable.

```
................
................
..######...#####
..#....#...#....
###....#...#....
.......#...#....
.......#...#....
.......#####....
................
................
```

- 28 path cells, **132 buildable cells**.
- The logical path is 29 000 units (29 cells) from entry to exit. The entry
  centre is (-500, 4500), the exit centre is (16500, 2500); both are one
  cell outside the grid, so enemies enter and leave off-screen.
- Tower positions are cell centres: `(x * 1000 + 500, y * 1000 + 500)`.
- Towers may be built on any in-bounds, non-path, unoccupied cell, including
  while a wave is running. Selling a tower frees its cell immediately.

## 2. Economy

| Item | Rule |
| --- | --- |
| Starting credits | 240 |
| Starting lives | 20 |
| Wave-clear bonus | `25 + 4 × wave` (wave 1 = 29, wave 20 = 105) |
| Kill bounty | Grunt 12, Runner 11, Brute 28, Boss 160 |
| Sell refund | floor(70% of all credits spent on that tower) |
| Starting state | wave 0, phase Build, 0 towers, 0 kills, 0 leaks |

A tower's "spent" value starts at its build cost and gains each upgrade
cost. Selling it refunds 70% of that total. Selling does not remove
projectiles already in flight.

## 3. Towers

All towers have three levels and start at level 1. Ranges are in cells,
intervals in seconds (ticks = seconds × 20). Upgrade costs are the price
from level 1→2 and 2→3.

| Tower | Cost | Upgrades | Damage L1/L2/L3 | Range L1/L2/L3 | Interval L1/L2/L3 | Special |
| --- | ---: | ---: | --- | --- | --- | --- |
| Ballista | 70 | 60 / 95 | 22 / 34 / 52 | 3.00 / 3.30 / 3.60 | 0.55 / 0.50 / 0.45 | Homing bolt; single target; physical |
| Mortar | 110 | 90 / 140 | 40 / 62 / 92 | 4.80 / 5.00 / 5.20 | 2.00 / 1.85 / 1.70 | Lobs at the target's position; splash radius 1.30 / 1.40 / 1.50 cells; physical |
| Frost | 90 | 75 / 110 | 6 / 10 / 15 | 2.40 / 2.60 / 2.80 | 1.00 / 0.95 / 0.90 | Hits every enemy in range; slow 30/40/50% for 1.8/2.0/2.2 s; physical |
| Arc | 140 | 110 / 170 | 20 / 30 / 42 | 2.80 / 3.00 / 3.20 | 1.20 / 1.10 / 1.00 | Hits up to 3 enemies (100% / 60% / 35% damage), each jump within 1.50 / 1.60 / 1.70 cells; ignores armor |

- Physical damage is `max(1, raw − armor)`; Arc is the only armor-ignoring
  tower. Frost's slow is applied only to enemies still alive after its
  damage pulse. Bounty is credited and kills are counted at the instant the
  killing damage is applied.
- A new slow replaces the current percentage only if it is at least as
  strong; the remaining duration is refreshed to the longer value. The
  current slow percentage is used for the whole movement tick, and the
  duration is decremented after movement. A slow that reaches 0 is cleared.
  Effective speed is `max(1, baseSpeed × (100 − slowPct) / 100)` with
  integer truncation; Boss resistance is already folded into `slowPct`.
- A Frost tower pulses only when at least one living enemy is in range. A
  tower's cooldown starts at 0; it fires on the first tick a valid target
  exists, then after its interval. Once fired, the cooldown runs down to 0
  even if no target remains; a ready tower simply waits and does not spend
  another cooldown while idle. Cooldowns advance only on Wave steps; nothing
  advances during the Build/intermission phase.
- A tower's range includes the boundary (`distance² ≤ range²`). Target
  modes (Ballista, Mortar, Arc): **First** = greatest path progress;
  **Strongest** = greatest current HP; **Nearest** = smallest squared
  distance to the tower. Ties use greater path progress, then lower enemy
  id. The mode defaults to First and cycles First → Strongest → Nearest.
- Arc's first target is chosen by the mode above. Each jump then selects
  the **nearest still-alive, not-yet-hit** enemy within jump range of the
  previous struck enemy; ties use greater path progress, then lower enemy
  id. Jumps can leave the tower's normal range. Dead enemies are skipped.
  Jumps are still resolved if the primary target dies to the primary hit.
  The primary hit is 100% of listed damage, the first jump 60% and the
  second jump 35%, with integer truncation; all Arc damage ignores armor.
- Ballista bolts are homing with a 3-update-tick timer. Mortar shells are
  fixed at the target's position at launch and resolve after 14 update
  ticks. If a Ballista target dies before impact the bolt is removed with
  no damage. Mortar shells still explode at their recorded position.
  Projectiles keep the damage, splash radius and source tower that were
  current when they were launched; upgrading or selling the tower does not
  change or cancel an in-flight projectile.
- Upgrading a tower preserves its id, level-independent target mode, and
  its current cooldown (it does not reset the timer). The new damage, range
  and interval apply to shots fired after the upgrade. Selling removes the
  tower immediately but not its in-flight projectiles.

## 4. Enemies

| Enemy | HP | Speed (cells/s) | Armor | Bounty | Leak damage | Slow resistance | Radius |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Grunt | 70 | 1.20 | 0 | 12 | 1 | 0% | 350 |
| Runner | 45 | 1.90 | 0 | 11 | 1 | 0% | 300 |
| Brute | 250 | 0.84 | 6 | 28 | 2 | 0% | 450 |
| Boss | 3000 | 0.68 | 10 | 160 | 10 | 50% | 700 |

Slow resistance multiplies the slow percentage, not its duration: a 30%
slow on a Boss is 15%. Enemies have no collision with each other, so
leaking and targeting remain deterministic. An enemy that reaches path
distance 29 000 is removed and its leak value is subtracted from lives.
The `radius` column is presentation metadata only; it is not used by any
rule, collision, range or targeting decision.

## 5. Wave table

`nK@d/g` means `n` enemies of kind K, first spawn at delay `d` ticks, then
every `g` ticks. Kinds: G = Grunt, R = Runner, B = Brute, X = Boss.
Delays and gaps are in ticks at 20 Hz. The schedule is sorted by time
stable across groups.

| Wave | Groups | Total | Bonus |
| ---: | --- | ---: | ---: |
| 1 | 4G@0/18 | 4 | 29 |
| 2 | 6G@0/16 | 6 | 33 |
| 3 | 5G@0/15, 4R@40/14 | 9 | 37 |
| 4 | 7G@0/14, 5R@60/12 | 12 | 41 |
| 5 | 1B@0, 7G@20/14, 6R@70/12 | 14 | 45 |
| 6 | 9G@0/13, 7R@50/11, 2B@30/90 | 18 | 49 |
| 7 | 3B@0/80, 7G@20/13 | 10 | 53 |
| 8 | 9G@0/12, 8R@40/11, 3B@30/85 | 20 | 57 |
| 9 | 4B@0/75, 9R@30/10, 8G@80/12 | 21 | 61 |
| 10 | 1X@0, 7G@30/12, 3B@70/80, 6R@110/10 | 17 | 65 |
| 11 | 10G@0/11, 10R@40/10, 3B@80/80 | 23 | 69 |
| 12 | 5B@0/70, 9G@20/12, 9R@60/10 | 23 | 73 |
| 13 | 12G@0/10, 10R@40/9, 4B@70/75 | 26 | 77 |
| 14 | 6B@0/65, 12R@30/9, 10G@50/10 | 28 | 81 |
| 15 | 12G@0/10, 10R@30/9, 5B@60/70, 1X@150 | 28 | 85 |
| 16 | 7B@0/60, 12G@20/10, 12R@40/9 | 31 | 89 |
| 17 | 14G@0/9, 12R@40/8, 6B@60/65 | 32 | 93 |
| 18 | 8B@0/58, 14R@20/8 | 22 | 97 |
| 19 | 14G@0/9, 12R@40/8, 7B@60/60, 1X@140 | 34 | 101 |
| 20 | 2X@0/100, 8B@30/55, 14R@60/8, 12G@90/9 | 36 | 105 |

- Total enemies: **414**; total leak value: **534**; Boss count: **5**.
- Total wave-clear bonus: **1340**.
- A wave ends only when its spawn queue is exhausted, no living enemies
  remain and no projectiles are in flight. The next wave starts only after
  the player starts it; there is no automatic intermission timer.

## 6. Tick order, victory and defeat

One `step()` while phase is Wave does exactly this, in order:

1. `tick` and `waveTick` increase; every spawn whose tick is now due is
   created at path distance 0.
2. Every living enemy moves by its current speed (after slow), then its
   slow duration decrements; enemies at or beyond path distance 29 000 leak.
   If lives reach 0 the phase becomes Defeat and the tick stops after
   cleaning up dead enemies.
3. Towers decrement cooldown; ready towers fire/pulse. Tower targeting sees
   the positions produced by step 2.
4. Projectiles decrement their timer; timer 0 resolves damage.
5. Dead enemies are removed. If the queue is exhausted and there are no
   enemies or projectiles, the wave completes: `wavesCleared` increments,
   the wave bonus is paid and phase becomes Build (or Victory after wave
   20).

Win: complete wave 20 with at least 1 life. Loss: lives reach 0. Commands
after Victory/Defeat return `game_over`; the app restarts with `Game()` or
`Game::reset()`. Losing all lives ends the run immediately even if enemies
from the same wave are still on the path. `step()` is a no-op outside Wave
phase, so cooldowns, projectiles and enemy positions never advance during
Build/intermission. Build, upgrade, sell and target-cycle commands are
accepted in both Build and Wave phases; `startWave` is accepted only in
Build. At the start of each step `waveTick` increases by 1 and every queued
spawn with `tick ≤ waveTick` is created; thus a delay-0 spawn arrives on the
first step and a delay-N spawn arrives when `waveTick` reaches N.

## 7. Player commands and final Unreal controls

The rule kernel exposes `buildTower`, `upgradeTower`, `sellTower`,
`cycleTarget`, `startWave` and `step`. Refusal reasons are static strings:
`game_over`, `invalid_kind`, `invalid_cell`, `path_cell`, `occupied`,
`insufficient_funds`, `no_tower`, `max_level`, `wrong_phase`,
`all_waves_done`. `buildTower` checks the phase, then the kind, then the
cell, then occupancy, then funds; refused commands never change state or
credits.

The final Unreal layer (not part of this bid-stage repository) uses:

| Input | Action |
| --- | --- |
| Mouse | Hover a cell; left click builds or selects a tower |
| 1 / 2 / 3 / 4 | Select Ballista / Mortar / Frost / Arc build mode |
| Esc or right click | Cancel build mode / clear selection |
| Click a tower | Select it; inspect level, target mode and sell value |
| U | Upgrade the selected tower |
| X | Sell the selected tower |
| T | Cycle the selected tower's target mode |
| Enter | Start the next wave (Build phase only) |
| P | Pause / resume |
| Tab | Cycle simulation speed 1× → 2× → 4× |
| H | Toggle the controls/help overlay |
| R | Restart from wave 0 |

The Unreal presenter owns pause and speed multipliers; the rule kernel
itself only steps ticks. Pause freezes stepping; restart calls `reset()`.

## 8. Determinism

`Game::hash()` is an FNV-1a 64-bit digest over every gameplay field
including ids, cooldowns, projectiles, spawn queue, credits, lives and
kills. Two runs driven by the same commands produce identical hashes.
There is no randomness, no time-based logic and no dependency on the render
frame rate, compiler or operating system. All arithmetic uses integers;
distance comparisons use squared distances; no division by a value that
can be zero.

## 9. Balance note

`tests/bot.cpp` is a deterministic scripted player that builds/upgrades 10
towers in a fixed order and starts each wave as soon as the previous one
ends. On the authoring machine it wins all 20 waves with 20 lives, 414
kills and 0 leaks (see `evidence/native_bot.txt`). It is a rule-level
regression player, not a human playtest. The economy is deliberately
generous after the early waves; the intended difficulty for a new player
is choosing the first four towers and surviving waves 5–10 with limited
credits.
