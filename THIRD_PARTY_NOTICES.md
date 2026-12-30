# Third-party notices

The repository's own source, tests, rule data and documentation are original
to this order and are licensed as stated in `LICENSE` (MIT) and
`LICENSE-DOCS.md` (CC BY 4.0). The only third-party code present in the
published files is the GCC runtime statically linked into the two Windows
executables.

## MinGW-w64 GCC 8.1.0 runtime

- Files affected: `bin/rift_tests.exe`, `bin/rift_bot.exe`.
- Components: GCC runtime library (`libgcc_s_seh-1`) and GNU C++ runtime
  library (`libstdc++`), statically linked into the executables.
- Source and license: GNU Project / MinGW-w64 GCC 8.1.0, distributed under
  the GNU General Public License version 3 with the GCC Runtime Library
  Exception version 3.1.
- License texts are included verbatim as
  `licenses/GPL-3.0.txt` and `licenses/GCC-RUNTIME-EXCEPTION-3.1.txt`.
- Upstream: <https://gcc.gnu.org/> and
  <https://www.gnu.org/licenses/gcc-exception-3.1.html>.
- The GCC Runtime Library Exception permits distributing compiled Target
  Code under terms of the distributor's choice, subject to its conditions;
  the project's own source remains MIT. The compiler itself, its header
  files and its runtime sources are not distributed in this repository.
- These binaries are included only as a convenience. The same executables
  can be rebuilt from the MIT-licensed source with a C++17 compiler; see
  `README.md` and `tools/verify.ps1`.

## Unreal Engine (not included)

Unreal Engine 5.4.4 is not present in this repository and is not
relicensed. The planned final package requires the user's own Epic Games
licence for the engine and any engine content used by the Unreal layer.
No engine content (including `/Engine/BasicShapes` meshes, its default font
or its basic material) is distributed as a standalone file here. The
engine's licence is separate from the MIT/CC BY 4.0 terms for the original
material.

## No other third-party material

No other third-party code, art, meshes, textures, fonts, audio, datasets,
map assets, real production data, personal data, credentials, cookies or
API keys are known to be included.
