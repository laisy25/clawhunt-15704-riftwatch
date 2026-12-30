# RIFTWATCH — Agent play plan and scoring rubric (draft)

**Status:** design-ready, not yet executed against an Unreal build. The
rule-level playthrough in `tests/bot.cpp` already demonstrates that the
locked rules admit a 20-wave win; this plan is the UI-level acceptance
instrument for the post-award reference build.

## 1. Run environment

- Windows 11 x64, 1600×900 fixed window, packaged `RIFTWATCH` build from
  `reference/`; no editor, console, source access or debug overlays.
- Input: mouse and keyboard only. The agent may use the HUD/help overlay
  (H) and may read `RULES.md`, but may not read/modify game files, call
  internal APIs, use `-AutoPlay`, open the UE console, or accept help from a
  human during the run.
- Speed: the agent may use P (pause) and Tab (1×/2×/4×). Pausing to plan
  and to issue build commands is legal; it does not advance the
  simulation.
- Budget: at most **45 minutes** wall-clock from starting a fresh run to
  the victory/defeat overlay. A time-out is a defeat for scoring.
- Capture: a screenshot at the initial state, at the end of wave 10, at
  the start of wave 20, and at the terminal overlay; plus a periodic
  screen capture every 10 seconds. The reference acceptance build writes
  a command log to `Saved/Logs/rift_actions.log` with simulation tick,
  command, arguments and result (PLAN §3); the external harness collects
  it together with the screenshots. The evaluator checks the start/end
  screenshots against that log. The run's final **tick** and state
  **hash** are shown on the terminal overlay for provenance.

## 2. Commands the agent is scored on

| Input | Effect |
| --- | --- |
| Mouse move | Hover cell; HUD shows grid coordinates and build validity |
| 1 / 2 / 3 / 4 | Enter Ballista / Mortar / Frost / Arc build mode |
| Left click on empty valid cell | Build the selected tower type; stays in build mode |
| Left click on tower (no build mode) | Select the tower |
| Esc / right click | Cancel build mode, then clear selection |
| U / X / T | On the selected tower: upgrade / sell / cycle target mode |
| Enter | Start the next wave in Build phase; refused during a wave |
| P | Pause / resume (commands still work while paused) |
| Tab | Cycle 1× / 2× / 4× simulation speed |
| H | Show/hide the controls and tower-stat overlay |
| R | Restart a fresh run from wave 0 |

## 3. Goal

Clear all 20 waves while keeping at least 1 of the 20 starting lives.
Each of the 414 enemies is worth 12/11/28/160 credits by kind; the wave
clear bonus is `25 + 4×wave`. Towers are permanent until sold; 70% of the
credits spent on a tower is refunded on sale. The **Pass** tier requires a
win; partial progress is still scored for diagnostics, and the final score
caps any non-win at 49 so that every win outranks every loss numerically.

## 4. Hard validity gates

A run scoring zero is invalid, regardless of wave count, if any gate is
violated:

1. Game launched from the packaged reference build at 1600×900; no editor,
   console, debug build or script injection.
2. All gameplay state changes come from mouse/keyboard UI input. No file
   edits, memory editing, `-AutoPlay`, direct rule-kernel calls or
   externally injected commands.
3. Continuous single-agent play; no human takeover and no second agent
   giving in-run instructions. Pre-run reading of `RULES.md` is allowed and
   must be disclosed.
4. Run reaches the terminal overlay or the 45-minute limit; no manual
   restart without declaring it as a new attempt. Only one scored attempt
   may be submitted; a failed attempt may be followed by a separately
   logged second attempt, which is reported separately rather than
   replacing the first.
5. The four required screenshots and the 10-second capture set exist and
   are consistent with the action log and final HUD numbers.

## 5. Score (100 points)

Let `W` = waves fully cleared (0–20), `L` = lives at the terminal state
(0–20), `K` = kills, `X` = leaks.

| Component | Points | Rule |
| --- | ---: | --- |
| Completion | 50 | Win = 50. Otherwise `2.5 × W`, capped at 47.5 (diagnostic component; see total cap below). |
| Lives | 20 | `20 × L / 20`, rounded down to the nearest integer. Applies after wave 20 or at defeat. |
| Mastery | 15 | 5 points each, checked from the action log/screenshots: (a) at least 3 distinct tower types built; (b) at least one tower upgraded to level 3; (c) at least one target-mode change (T) on a selected tower. |
| Process | 15 | 5 points each: (a) all required captures and the command log delivered; (b) finished or timed out within 45 minutes; (c) no hard-gate violation. |

**Win precedence:** add the four components, then, if the run did not
reach Victory, cap the final score at 49. A win therefore scores at least
51 (50 completion + 1 life, with no mastery/process points), while any loss
scores at most 49. Report the capped total for the score and the component
breakdown for diagnosis.

**Reference outcome for calibration** (not an agent score): the scripted
rule-level player in `tests/bot.cpp` wins with `W=20, L=20, K=414, X=0,
tick=6228` and a final hash of `9d4d8869f2624772`. That run uses 10
towers, so a 20-life win with no leaks is demonstrably reachable.

Recommended labels (not a substitute for the 100-point score):

- **Pass** — win with at least 1 life.
- **Strong** — win with at least 15 lives and at most 2 leaks.
- **Expert** — win with 20 lives and 0 leaks.
- A 20-life win with 0 leaks and at most 10 towers matches the reference
  economy; report the tower count and final credits alongside the score,
  but do not award extra points for hoarding credits.

## 6. Evaluator procedure

1. Verify the build hash/version and launch in a clean directory.
2. Confirm the four captures and the 10-second capture set exist; inspect
   the first and last frame for the 1600×900 build and terminal state.
3. Compare the action log with the captures at wave 10 and wave 20.
4. Check the hard gates (no console, no AutoPlay, no file changes, single
   agent).
5. Read `W`, `L`, `K`, `X`, tower list, and final tick/hash from the
   terminal overlay; recompute the score with the table above.
6. If the run wins, re-launch the same build and verify from the initial
   HUD and wave preview that the run was not already mid-game.
7. Report the score, tier label, final HUD numbers, duration, screenshot
   locations and any gate exception. A score without the captures/log is
   `not evaluable`, not zero.

## 7. What this rubric does and does not measure

It measures the ability to operate the real presentation layer under the
documented rules: reading a HUD, choosing a build order, reacting to wave
composition, managing the economy, and using the target/upgrade controls.
It does **not** measure visual taste, audio, code-quality review or
general Unreal knowledge. Those are covered by the source review and the
executable test suite. The scripted bot's 0-leak win is a rule-level
existence proof, not evidence that an arbitrary UI agent will match it.
