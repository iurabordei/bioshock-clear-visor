# Changelog

## 1.1.0 - 2026-12-21

### Added
- Support for the original BioShock (2007, Steam, DirectX 9): new rules in `dist/original-2007/`.
  Install ReShade as `d3d9.dll` in `Builds\Release`. Tested in Proving Grounds.
- Separate release zips per game: `-Legacy.zip` and `-Original2007.zip`.

### Changed
- The Legacy Edition config moved to `dist/legacy/`. Its rules are unchanged.
- The add-on log now reports version 1.1.0. The add-on code itself is otherwise unchanged.

## 1.0.0 - 2026-12-20

### Added
- First release for BioShock Legacy Edition / Remastered (DirectX 11).
- Hides the helmet frame, the visor glass and their lighting passes. F7 toggles it.
