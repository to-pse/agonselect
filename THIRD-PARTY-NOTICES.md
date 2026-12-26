# AGONSELECT 0.1.0 — notices and source revisions

AGONSELECT is distributed under the [GNU GPL version 3 or later](LICENSE),
without warranty. It **statically links an LGPL v3 runtime**. See the
[license index](LICENSES/README.md). Preserve the individual source notices.

## Game geometry and AGONVEC

`src/models.h` adapts the following GPL-3.0-or-later data on 26 December
2026 for standalone previews, Copyright (C) 2026 Tobias Erichsen:

- AGONOIDS 0.2.2, `3d74443bed0a79d424377141bc2eb7220b45f127`,
  `include/geometry_tables.h`: one ship pose and three asteroid contours.
- AGONZONE 0.2.0, `f384a8f031c28b93a2f0fa4c0e538ad386e1234f`,
  `src/tank.inc` and `src/wireframe.c`: standard tank geometry and one
  quadrant of the Q14 sine table, stored unsigned.

AGONVEC 0.1.11, `ab162d8daf3f5a352b2d13fb5aa0f38930044632`,
Copyright (C) 2026 agonvec contributors and Tobias Erichsen, GPL-3.0-or-later.
The build uses CLI, decimal, config, clock, display, font, input, MOS
environment lookup, PLOT, text and VDP modules. The vector strokes derive
from AGONOIDS `src/vectorfont.c` and AGONZONE `src/vector_hud.inc`.

## ez80math

ez80math 0.1.10, `0b5a790d9ee4077db13ba55d2b5c77424df8803f`,
Copyright (C) 2026 Tobias Erichsen. Retain the [MIT license](LICENSES/MIT-ez80math.txt)
and the [original MIT notice for signed-12 projection](LICENSES/MIT-Signed12.txt)
from AGONZONE 0.1.23.

## Runtime and relinking

AGONRUNTIME-ADDON 0.1.5, `71159035580185212f9bd44f477ffda9bfe3a6d6`,
supplies the modified [LGPL v3](LICENSES/LGPL-3.0.txt) agondev runtime
and [MIT](LICENSES/MIT.txt) additions, Copyright (c) 2026 Tobias Erichsen.
Its December 2026 changes include heap-free startup, static exit handling,
independent signed comparison and joystick port definitions. Keep its
source notices, change descriptions, build rules and license files.

The only additional SDK archive member is `mos_oscli.o`, unmodified from
[agondev v0.23](https://github.com/AgonPlatform/agondev/blob/43b66c104c5b99a3048a4905f6dd8c8e1f8d2af3/src/lib/libmos/mos_oscli.src).
See the [maintainer's clarification](https://github.com/AgonPlatform/agondev/issues/59#issuecomment-7671949799)
on AgDev, CEdev and LGPL v3 runtime origins. Paul Cawte's startup derives
from CE Toolchain startup and parts of Dean Belfield's `init.asm` (2023).
Retain the [Agon BBC BASIC ADL zlib notice](LICENSES/Zlib-agon-bbc-basic-adl.txt),
Copyright (c) 1984–2000 R.T. Russell. The startup is an altered version.

For binary distribution supply the complete matching application, module,
runtime and wrapper sources, build scripts, license texts and installation
instructions alongside the binary. Permit modification and reverse
engineering for debugging modifications under LGPL §4. To relink, follow
the [build instructions](README.md#build) in a fresh tree with the modified
runtime (`AGONRUNTIME_ADDON_DIR`), or use `make OSCLI=/path/to/mos_oscli.o`
with a replacement wrapper. Install the resulting BIN as described in the README.
