# Changelog

## Portfolio packaging

- Organized the source, runtime assets, documentation, and build workflow.
- Added a CMake configuration pinned to raylib 6.2.
- Changed runtime asset lookup to resolve resources relative to the executable.
- Added persistent best-level and best-score records using `records.cfg`.
- Removed an unused font allocation and guarded the settings-image loading path.
- Excluded generated binaries and player-specific save/profile data from the repository package.
