# AGONSELECT 0.1.0

A vector carousel for AGONOIDS and AGONZONE on Agon MOS 3.0.2.
The selector runs as a MOSlet at `&B0000`; the games run at `&40000`.
Exiting a game returns to the same selection.

## Build

Use [agondev 0.23](https://github.com/AgonPlatform/agondev/releases/tag/v0.23),
GNU Make and sibling checkouts of AGONVEC 0.1.11, AGONRUNTIME-ADDON 0.1.5
and ez80math 0.1.10. See [source revisions and licenses](THIRD-PARTY-NOTICES.md).

```sh
export PATH=/opt/agondev-0.23/bin:$PATH
make -C ../ez80math lib   # if the archive has not been built
make
```

The `-Oz` build limits code and static data to 24 KiB; the next 8 KiB are
reserved for the stack. Check `bss_end` in `bin/agonselect.map` after edits.

## Install and play

Copy `bin/agonselect.bin` to **`/mos/agonselect.bin`** and put the original
`/agonoids.bin` and `/agonzone.bin` in the SD root. Keep the standard
`Moslet$Path` of `/mos/`. Run `agonselect` or `%RUNBIN /mos/agonselect.bin`.
Do not run the selector from the root or launch another MOSlet from it.

- **Left / Right** on either joystick or the keyboard: cycle games.
- **Fire 1 / Space / Enter**: start on release. Release controls after returning.
- **Q / Escape**: exit to MOS.

The selector uses `AgonVec$Aspect` (default `4:3`). Use `SET AgonVec$Aspect 16:9`
for a shared widescreen setting or `agonselect --aspect=16:9` for the
selector alone. Game arguments are independent.

## Optional configuration

Copy [agonselect.cfg.example](agonselect.cfg.example) to `/mos/agonselect.cfg`.
Missing files or keys keep the built-in defaults. Example:

```ini
# Paths are absolute, even when launching from another directory.
agonzone.path=/games/agonzone.bin
agonzone.args=--aspect=16:9
```

Use `agonoids` or `agonzone` with `.path` or `.args`, one setting per line.
The last setting wins. Use ASCII, LF or CRLF, up to 512 bytes total.
Blank lines and lines beginning with `#` are ignored.

- Paths: at most 63 bytes, outside `/mos/`, ending in `.bin`. Use letters,
  digits, `_` and `-` in names, `/` between components. No relative segments.
- Arguments: at most 79 bytes, empty or space-separated `--option` or
  `--option=value` tokens. Values may also contain `.`, `:` and `/`.
  No quotes, redirection or command substitution.

Invalid configuration stops at the MOS prompt with an error. A missing game
is reported in the carousel; select another game or exit to fix the path.

## Add a game

Add a row to `table` in `src/games.c` and a preview function like those in
`src/preview.c`. Use a unique lowercase key and a short vector label.
Draw into the supplied writer; the small preview uses a fixed angle.
Only use compatible ADL applications that stay below `&B0000` (including
stack and BSS), run no MOSlets and return normally. Rebuild and retest.

See the [roadmap](ROADMAP.md) for proposed support for adding applications
and games through `agonselect.cfg`.

GPL-3.0-or-later. Includes a statically linked LGPL v3 runtime.
See [LICENSE](LICENSE) and [third-party notices](THIRD-PARTY-NOTICES.md).
