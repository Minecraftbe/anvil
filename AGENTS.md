# Anvil personal fork

This repository is the personal UI fork at [Minecraftbe/anvil](https://github.com/Minecraftbe/anvil).
Keep the upstream behavior of the EU4 1.37.5 plugin loader intact.

## Scope

- Work on the Manager, in-game overlay and shared UI only. Changes may cover
  themes, colors, typography, spacing, layout, visual feedback and accessibility.
  Keep appearance preferences local to the UI. Preserve existing defaults unless
  the owner requests a change.
- Preserve game behavior, loader and plugin logic, hooks, APIs, permissions,
  approvals, installation, updates, network behavior, catalogs and game settings.
  Never edit eu4.exe. Avoid unrelated refactors or dependency changes.
- Limit documentation and workflow changes to supporting this fork's UI work
  or explicit owner requests. Keep publishing disabled.
- Write code and documentation in English. Follow [UI guidelines](docs/ui-guidelines.md)
  for accessibility, localization, keyboard navigation and clear state indicators.
  Use the fork's Material theme where upstream styling differs. Consult the relevant
  sections of [the design index](docs/design.md) as needed. Do not imply affiliation
  with Paradox Interactive.

## Commits and delivery

- Work directly on main in Minecraftbe/anvil. Make small, focused Conventional
  Commits as each change is complete. Preserve individual commits when integrating
  branches. Review the diff and run git diff --check before pushing.
- Verify that origin points to https://github.com/Minecraftbe/anvil.git and push
  with `git push origin main`. If HTTPS authentication fails, report it and keep
  using origin. Do not switch to SSH or change credentials without the owner's request.
  Never force-push, overwrite unrelated changes or bypass branch protection.
- Do not open pull requests or push changes to upstream. Do not create tags,
  publish releases, mirror downloads or deploy websites.

## Cloud builds only

- Use [GitHub Actions build](https://github.com/Minecraftbe/anvil/actions/workflows/build.yml)
  for compilation, tests, packaging and screenshots. Builds are manual only.
  Use Run workflow when the owner requests a build. Keep routine pushes free of CI runs.
- Do not configure, compile, run CTest or generate screenshots locally unless
  the owner explicitly requests local validation. Keep local checks to source
  and diff review.
- Check requested runs when accessible. Report any failure or
  unverified status accurately. The anvil-manager-<sha> artifact contains
  AnvilManager.exe and anvil-manager-screenshots-<sha> contains UI previews.
