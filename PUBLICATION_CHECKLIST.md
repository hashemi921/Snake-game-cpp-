# Publication checklist

Complete these items before making the GitHub repository public or sharing the repository link as a finished public release.

- [ ] Confirm that every image, icon, sound, and other non-font asset in `assets/` and `docs/media/` is original or cleared for redistribution. See `ASSET_RIGHTS.md`.
- [ ] Choose and add a license for the original game code. Do not apply a license to assets you do not own.
- [ ] Build from a clean clone on the intended Windows toolchain.
- [ ] Launch the generated executable and test menu navigation, settings, profile/avatar loading, gameplay, enemy combat, bosses, checkpoint restart, Game Over, and Level 100 victory.
- [ ] Check that local profile and progression files are not tracked by Git (`git status --short`).
- [ ] Add genuine gameplay screenshots or a short capture to the README once recorded from the running game. The existing images are title/skin artwork, not gameplay screenshots.
- [ ] Replace the generic repository description with a short summary and add relevant topics such as `cpp`, `raylib`, `game-development`, and `snake-game`.
