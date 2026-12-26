# AGONSELECT roadmap

## 0.2.0 — Third-party applications and games (tentative)

These are proposals, not committed features or a release promise.

### Register applications in the carousel

Extend the optional `/mos/agonselect.cfg` so users could add applications
and games to the existing carousel without rebuilding AGONSELECT. Each
entry would have a display name, an absolute executable path, optional
command-line arguments and a choice of built-in icon.

Keep AGONOIDS and AGONZONE as built-in entries with their dedicated
animated previews. Existing `.path` and `.args` settings should continue
to work without changes. With no configuration file, the carousel should
still show both games.

### Built-in vector icons

Start with five static icons:

- Generic application (default when no icon is specified)
- Arcade game / joystick
- Terminal
- Document / editor
- Utilities / tools

Simple icon animations could follow later.

### Compatibility and memory limits

- Keep AGONSELECT as a MOSlet with 24 KiB for code and static data
  (`&B0000`–`&B5FFF`) and 8 KiB for the stack (`&B6000`–`&B7FFF`).
- Use fixed-size configuration storage without dynamic allocation.
  Determine the maximum number of additional entries from link-map and
  stack measurements with the new parser, icons and full-length entries.
- Document the requirements for normal ADL applications: load at `&40000`,
  keep code, data, BSS and stack below `&B0000`, and return normally.
- Validate paths and arguments before launch. Reject targets in the
  effective MOSlet path. Applications must not invoke other MOSlets,
  which could overwrite AGONSELECT before control returns.

External icon files, automatic application discovery and arbitrary MOS
commands are outside the initial scope.
