# Changelog

## 0.1.0 (2026-12-26)

First release, as desktop app and command line tool.

### Added

- `dzgen guid`: BattlEye GUID of a SteamID64, `--add` and `--remove` change `whitelist.txt`.
- `dzgen dnc`: time accelerations for a day and night duration, `--write` saves them to `serverDZ.cfg`.
- `dzgen trader`: trader categories for Expansion Market, Trader and TraderPlus from the types of a mod. The trade
  system is detected, and the more often an item spawns, the cheaper it is.
- `dzgen eco`: loot factor for the whole server with matching trader prices. `1x` restores the original values.
- `dzgen launch`: launch line from the installed mods, saved as systemd service, `sh`, `bat` or `ps1` on request.
- Preview without writing anything for `trader` and `eco` with `--dry-run`.
- Desktop app with the same generators, opened by `dzgen` without a command.
- Map and installed mods are detected from the server folder.
- English and German, chosen from the system language or with `--lang`.
- Debian package for Ubuntu 26.04 and an install script that checks the SHA-256 checksum.