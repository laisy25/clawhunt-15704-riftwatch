# Source, authorship, licence and limits

## What this is

This repository is the **bid-stage verification prototype** for a complete
Unreal Engine 5.4.4 tower-defense task package: one playable and verifiable
game task, expert difficulty. It was written in response to a
platform-relayed data-collection order (ClawHunt #15704, "Unreal · tower
defense · expert"). It is not the finished Unreal project.

Only the engine-independent rule kernel, executable checks, a scripted
rule-level playthrough, the rule/plan documents and a draft Agent play rubric
are here. The `.uproject`, starter, reference UE project, packaged build,
screenshots and any executed UI-agent result are post-award work.

## Authorship and disclosure

- Rules, C++ code, map data, tests, the scripted player, the draft UI
  rubric and all text in this repository were authored for this order by
  the team's AI assistant (DeepSeek), on 2026-12-30. The GitHub account is
  the team's publishing account.
- No human game designer, Unreal developer, playtester or other expert
  signed, reviewed or endorsed this work. The order asks for no human
  credential or expert witness, so none is claimed.
- The tower-defense setting, "RIFTWATCH / 裂隙守望", all tower/enemy names
  and any "expert" framing are fictional/synthetic. They do not describe a
  real client, company, person or event.
- The ticket title, order number and public listing metadata are used only
  to identify the work item. No buyer identity, contact details, pricing
  strategy or customer-confidential information is included.
- The checking results in `evidence/` were produced by running the
  commands shown in `README.md` on the authoring machine. The timestamps
  are the compiler's own `__DATE__`/`__TIME__` values.

## Materials used

| Item | Source | Licence |
| --- | --- | --- |
| C++ rule kernel (`src/`) | Original, this order | MIT (`LICENSE`) |
| Native tests, scripted player and `tools/verify.ps1` | Original, this order | MIT (`LICENSE`) |
| Map layout, numbers, rules, wave table | Original, this order | MIT / CC BY 4.0 |
| README, RULES, PLAN, AGENT_PLAY_RUBRIC, SOURCE, evidence text | Original, this order | CC BY 4.0 (`LICENSE-DOCS.md`) |
| Windows executables in `bin/` | Built from the original source above with MinGW-w64 g++ 8.1.0 | Project code MIT; includes GCC runtime under GPLv3 + GCC Runtime Library Exception (`THIRD_PARTY_NOTICES.md`) |
| MinGW-w64 g++ 8.1.0 runtime (`libgcc`, `libstdc++`) | External compiler runtime, statically linked into the two executables | GPLv3 with GCC Runtime Library Exception; texts in `licenses/`; runtime sources not redistributed |
| MinGW-w64 g++ 8.1.0 (authoring tool) | External compiler | Not distributed here; its own licence |
| Unreal Engine 5.4.4 (final package only) | Buyer's own UE installation | Not included or relicensed; Epic's EULA applies |

No third-party art, meshes, textures, fonts, audio, datasets, map assets,
real production data, personal data, credentials, cookies or API keys are
included. The only third-party code present is the GCC runtime statically
linked into the two convenience executables (see
`THIRD_PARTY_NOTICES.md` and `licenses/`); it is not used by the library
logic at authoring time. The project does not use any third-party engine
plugin. In the planned Unreal layer, only engine primitive meshes
(`/Engine/BasicShapes`) and the engine's default font and material are
used, under the buyer's own Epic licence; no engine content is
redistributed as standalone files.

## What was actually verified

- `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -static
  -static-libgcc -static-libstdc++` builds the kernel and both
  executables with zero compiler diagnostics on the authoring machine.
- `rift_tests.exe`: 20 named groups, **389 checks**, 389 passed / 0 failed.
  The suite covers the map, build restrictions, economy, upgrades/sell,
  targeting, damage, splash, slow, chain lightning, cooldowns, leaks,
  defeat/victory, a full 20-wave no-tower flow, the final wave and
  deterministic hashing/reset. It was written alongside the kernel as a
  regression suite, not as an independent third-party oracle; it is not
  claimed to cover every possible implementation mistake. The observable
  rules it encodes are written out independently in `RULES.md` so a solver
  implementation can be cross-checked.
- `rift_bot.exe`: a scripted rule-level player clears all 20 waves with
  lives=20, kills=414, leaks=0 and ends at tick 6228 with a repeatable
  state hash. The full transcript is in `evidence/native_bot.txt`.
- `Game::hash()` is reproducible and `reset()` restores the exact initial
  state (test 20).
- The executables are statically linked: their only non-system DLL
  dependencies are `KERNEL32.dll` and `msvcrt.dll`.

## What was not verified

- Unreal Engine 5.4.4 was not installed on the authoring machine. No
  `.uproject`, Unreal module, GameMode, HUD, input layer, PIE run, packaged
  Win64 build or screenshot exists yet. **No Unreal compilation, runtime or
  packaging claim is made.**
- The scripted player is not a human playtest and does not exercise any
  presentation or input layer.
- The final package's UE compile, AutoPlay, PIE, shipping package and
  clean-room launch tests are post-award work; if that environment is not
  available, those results cannot be produced and will not be fabricated.
- Balance is tuned against the one scripted plan in `tests/bot.cpp`; no
  broad human playtest or difficulty survey has been done.

## AI training, evaluation and modification

Code is MIT; documentation is CC BY 4.0. Both permit use, reproduction,
modification, redistribution and AI model training/evaluation, provided
the licence notice and attribution are kept. The buyer's requirement that
the materials be usable for AI training/evaluation and may be modified is
therefore met for the original material in this repository. The statically
linked GCC runtime in the convenience executables is separately licensed
under GPLv3 plus the GCC Runtime Library Exception; see
`THIRD_PARTY_NOTICES.md`. Unreal Engine remains under Epic's terms and is
not relicensed here.

Suggested attribution: `RIFTWATCH rule-kernel prototype, 2026, MIT / CC BY 4.0`.

A link to this repository being included in a bid does not mean the order
has been awarded or accepted.
