# Delivery plan — from this prototype to the complete Unreal task package

This repository is the **bid-stage rule-kernel verification slice** for a
complete Unreal tower-defense task package. It exercises and regression-checks
the rules, economy, wave flow and a full 20-wave win with native executable
checks. It is not
the final Unreal project and makes no claim of Unreal compilation, PIE or
packaging.

## 1. Final package layout (post-award)

```
task/                 original requirement text, task prompt, rubric-ready spec
starter/              minimal UE 5.4 C++ project (opens, compiles, empty grid)
reference/            complete UE 5.4 C++ project implementing RULES.md
runtime/              exact UE/VS/SDK requirements and build/package scripts
acceptance/           acceptance matrix + executable tests + Agent play rubric
docs/                 design log, AI trace, asset/source register, playtest
licenses/             MIT, CC BY 4.0, GCC runtime texts, engine-content notice
evidence/             native test logs, UE build/PIE logs, hashes, screenshots
```

The final package will use the same MIT / CC BY 4.0 terms as this
prototype. It will contain no third-party art, audio, fonts, code, real
data, credentials or client-confidential material.

## 2. Target environment

- **Engine:** Unreal Engine 5.4.4, Windows x64, C++ project.
- **Toolchain:** Visual Studio 2022 17.8+ with Desktop development with
  C++, Windows 10/11 SDK 10.0.22621, .NET SDK required by UBT.
- **Machine:** Windows 10/11 x64, 16 GB RAM minimum, DX11/DX12 GPU or a
  remote/cloud UE build machine. The packaged build is Win64.
- **Build:** `Build.bat Riftwatch Win64 Development` for the editor target
  and `RunUAT BuildCookRun` for the Shipping package.
- **Runtime:** no external services, accounts or network access; engine
  content is covered by the buyer's own Epic licence. The engine itself is
  not redistributed.
- **Authoring environment today:** Windows 11 x64, MinGW-w64 g++ 8.1.0,
  no Unreal Engine installation. The 389-check rule kernel is verified
  here; the UE layer is not.
- **Provisioning gate (external dependency):** the post-award UE build
  needs a licensed UE 5.4.4 + VS2022 Windows machine. Preferred path is to
  install UE 5.4.4 on a team/purchaser-provided build machine under the
  owner's Epic account; if that is not available, the buyer must provide a
  preinstalled UE 5.4.4 environment (or remote build runner). Without such
  an environment no UE compile, PIE, package or screenshot can be produced,
  and the delivery will say so rather than invent a log. This is the
  single largest delivery risk and is called out in the bid.

## 3. Unreal layer architecture

The integer rule kernel (`rift_core.h/.cpp`) is compiled unchanged into the
UE module and drives every gameplay rule. Unreal only presents, accepts
input and schedules ticks:

- `ARiftGameMode` — owns one `rift::Game`; maps cell ↔ world, dispatches
  `build/upgrade/sell/cycleTarget/startWave`, converts wall-clock time to
  20 Hz fixed steps with speed 1×/2×/4× and pause.
- `ARiftPlayerController` — visible mouse cursor; mouse hover to cell;
  left-click build/select; 1–4 build modes; `U` upgrade, `X` sell, `T`
  target, `Enter` next wave, `P` pause, `Tab` speed, `H` help, `R` restart.
  Uses engine key polling; no input asset is required.
- `ARiftHUD` — `AHUD::DrawText/DrawRect` using the engine's default font for
  wave, lives, credits, kills/leaks, wave preview, build hints, selected
  tower card, target mode, sell value and win/lose overlay. The terminal
  overlay additionally shows final wave, final tick and the 64-bit state
  hash for the Agent-play provenance check. No UMG assets.
- `ARiftViewActor` — spawns the 16×10 board, fixed path, hover/validity
  highlight, towers, enemies, shells/bolts and the fixed orthographic
  camera from engine primitive meshes (`/Engine/BasicShapes`). All colours
  come from a runtime `UMaterialInstanceDynamic` of the engine's basic
  shape material; there are no imported meshes, textures, fonts or sounds.
- `RiftAutoPlay` — optional command-line smoke path (`-AutoPlay`): replays
  the same deterministic build plan as `tests/bot.cpp` inside the UE
  process and writes a concise log. It is a convenience, not a substitute
  for the native 389-check suite.
- **Acceptance instrumentation** (reference build only): every accepted
  command is appended to `Saved/Logs/rift_actions.log` as a line with
  simulation tick, command, arguments and result; the terminal HUD shows
  final tick/hash. The external Agent-play harness captures the 1600×900
  window every 10 seconds and at the four required checkpoints. The app
  does not implement an in-game recorder and does not enable `-AutoPlay`
  during a scored Agent run.

The game is deliberately asset-free: a blank engine lighting setup,
primitive silhouettes, labels, HUD bars and tower cards carry all
information. This keeps the origin/licence path simple and the package
small.

## 4. What is in the final reference and starter

**Reference (`reference/`)** — full UE 5.4.4 project with the kernel,
three-level towers, four enemy types, 20 waves, five Bosses, target modes,
armor, slow, splash, chain lightning, build/upgrade/sell, deterministic
step order and win/loss overlay. Includes an `-AutoPlay` smoke path and a
one-command `Package.ps1`.

**Starter (`starter/`)** — a minimal UE 5.4.4 C++ project with the empty
16×10 board, camera, lighting, module files and a `TASK.md`/`RULES.md`
pointer. No gameplay rule implementation. The task solver implements the
rule kernel and presenter against the same documented observable
behaviour. The original requirement is the client-facing task text plus
the locked rules; the starter contains no reference solution.

**Agent-play acceptance (draft in `AGENT_PLAY_RUBRIC.md`)** — after the UE
build exists, the rubric is exercised against the packaged reference
build. It defines 45-minute runs, hard gates, 100-point scoring, capture
points and terminal tick/hash provenance. The current document is a design
draft; no UI-agent result is claimed yet.

## 5. Verification plan and acceptance mapping

| Client acceptance criterion | Deliverable | How it is checked |
| --- | --- | --- |
| 1. Complete Unreal tower-defense task: original requirement, starter/assets, runtime, reference | `task/`, `starter/`, `runtime/`, `reference/` | Directory manifest; starter opens and compiles; reference opens, PIE runs; runtime document lists exact UE/VS/SDK versions |
| 2. Reference project runs in the stated environment; playable and verifiable | `reference/`, packaged `RIFTWATCH-Win64.zip`, build log | Clean UE 5.4.4 Win64 Development/Shipping builds; PIE and packaged launch; all 20 waves cleared by `-AutoPlay`; screenshots and log captured |
| 3. At least one acceptance material (two preferred) | `acceptance/rift_tests.exe`, source tests, Agent play rubric | 389-check native suite runs with 0 failures; scripted full run wins; Agent rubric has exact controls, goals, scoring and pass/fail gates |
| 4. Each acceptance item ties to the original requirement with a clear pass condition | `acceptance/ACCEPTANCE_MATRIX.md`, `tests/tests.cpp` | Line-by-line matrix from RULES.md requirements to assertions/play checks; TM-01…TM-20 test groups; expected values documented |
| 5. Source and license register | `SOURCE.md`, `LICENSE`, `LICENSE-DOCS.md`, `licenses/` | Register of every file and material; MIT code, CC BY 4.0 docs, Epic engine-content notice; no third-party assets |

Verification is layered:

1. **Native rule kernel:** `g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`
   builds with zero warnings; 389 checks pass; the scripted 20-wave run
   wins 20/20 lives with 414 kills and 0 leaks.
2. **UE compile and PIE:** clean editor target and Shipping package; a
   log marker is written after the 20-wave AutoPlay run.
3. **Play surface:** fixed 1600×900 window, orthographic board, mouse
   build/select, keyboard control; screenshots of build mode, a Boss wave,
   victory and defeat.
4. **Packaging:** Win64 zip, SHA-256, launch smoke from the extracted zip
   on a clean directory (no editor, no source).

The current prototype already discharges layer 1. Layers 2–4 are
post-award work; no Unreal result is claimed here. The authoring machine
used for this repository has MinGW g++ 8.1.0 but no Unreal installation,
so UE logs from this stage do not exist and will not be invented.

## 6. Schedule (64 h target, within the 72 h limit)

| Gate | Work | Output |
| --- | --- | --- |
| 0–8 h | Freeze RULES.md; copy kernel into UE module; fix integer-width/compiler issues; build editor target | clean UE Development build |
| 8–24 h | GameMode/controller/HUD/view; 20 Hz accumulator; mouse/keyboard; win/lose overlay | PIE playable with all rules |
| 24–36 h | Tune presentation; capture build/Boss/victory/defeat screenshots; AutoPlay; first Shipping package | playable Win64 build |
| 36–48 h | Extract starter; add acceptance matrix, Agent rubric and AutoPlay evidence; clean room launch test | starter + reference + acceptance pack |
| 48–58 h | Source/license register, design-change log, AI trace, playtest notes; final QA of every criterion | complete docs |
| 58–64 h | Buffer for engine-version fixes, repackage, hash and delivery note | final package |

If the UE 5.4.4 build reveals API differences, the first fix window is
within the 0–8 h gate; any scope change that affects the rule set will be
reported rather than silently changing RULES.md.

## 7. Rights and publication basis

- All source, rules, waves, tests, bot, names and text in this repository
  were authored for this order. No external code, art, fonts, audio, data
  or person's identity is used or implied.
- Code: MIT. Documentation: CC BY 4.0. Both allow training, evaluation,
  modification and redistribution with notice.
- Unreal Engine is not included or relicensed: the user needs their own
  UE 5.4.4 installation under Epic's terms. Engine primitive content is
  used only under that licence and is not redistributed separately.
- There is no real client, production data, credential, personal data or
  confidential material in this repository.
- The setting, order names, tower names, enemy names and "expert" framing
  are fictional/synthetic. No human expert, studio, playtester or client
  signature is claimed.
