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
  Apply Material Design only to the desktop Manager. Keep the in-game UI
  aligned with upstream when syncing or changing shared widgets. Consult the relevant
  sections of [the design index](docs/design.md) as needed. Do not imply affiliation
  with Paradox Interactive.

## Commits and delivery

- Work on `material-design` in Minecraftbe/anvil. Check the branch before editing.
  Keep `main` identical to upstream via Sync fork. All fork changes, including
  these instructions, belong on `material-design`.
- Make small Conventional Commits. Describe the purpose, affected components
  and verification in each commit. Preserve individual commits. Review the
  diff and run `git diff --check` before pushing.
- Verify that origin points to https://github.com/Minecraftbe/anvil.git and
  push with `git push origin material-design`. If HTTPS authentication fails,
  report it and keep using origin. Do not switch to SSH or change credentials
  without the owner's request.
- Follow [the branch guide](docs/material-design.md) after an upstream sync.
  Merge into the published branch. Rebase only unpublished work.
  Never force-push, overwrite unrelated changes or bypass branch protection.
- Do not open pull requests or push changes to upstream. Do not create tags,
  publish releases, mirror downloads or deploy websites.

## Cloud builds only

- GitHub Actions is disabled across the fork. Keep it disabled. The default
  branch contains upstream publishing and scheduled jobs. The manual workflow
  on `material-design` is dormant. If a build is requested, explain this
  constraint and agree on a safe cloud build arrangement with the owner first.
- Do not configure, compile, run CTest or generate screenshots locally unless
  the owner explicitly requests local validation. Keep local checks to source
  and diff review. Check requested runs when accessible and report any failure
  or unverified status accurately.
