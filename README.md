<!--suppress HtmlDeprecatedAttribute -->
<p align="center">
  <img src="assets/dzgen-logo.svg" width="160" alt="dzgen" />
</p>

<p align="center">Generator for DayZ server files, as desktop app and command line tool.</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-0.1.0-b210f2" alt="Version 0.1.0" />
  <img src="https://img.shields.io/badge/C%2B%2B-26-00599c" alt="C++26" />
  <img src="https://img.shields.io/badge/Qt-6-41cd52" alt="Qt 6" />
  <img src="https://img.shields.io/badge/platform-linux-0c0a11" alt="Platform Linux" />
  <img src="https://img.shields.io/badge/license-MIT-b210f2" alt="License MIT" />
</p>

## Installation

Ubuntu 26.04 or newer:

```sh
curl -LsSf https://raw.githubusercontent.com/KarnesTH/dzgen/main/install.sh | sh
```

The script checks the SHA-256 checksum and installs the package with `apt`. `sudo apt remove dzgen` removes it again.

From source, with a C++26 compiler, CMake 4.3, Ninja and Qt 6 (Widgets, Svg, Linguist Tools):

```sh
cmake --workflow release
cmake --install build/release --prefix ~/.local
```

## Usage

`dzgen` without arguments opens the desktop app, with a command it runs in the terminal. Run the commands inside the
DayZ server directory, the one with `serverDZ.cfg`.

| Command                   | Description                                                                         |
|---------------------------|-------------------------------------------------------------------------------------|
| `dzgen`                   | Open the desktop app                                                                |
| `dzgen guid <steamid>`    | BattlEye GUID of a SteamID64; `--add` and `--remove` change `whitelist.txt`         |
| `dzgen dnc <day> <night>` | Time accelerations for a day and night duration; `--write` saves to `serverDZ.cfg`  |
| `dzgen trader [source]`   | Trader categories with prices from the types of a source; `--dry-run` only previews |
| `dzgen eco [factor]`      | Loot factor for the whole server, trader prices follow; `1x` restores the originals |
| `dzgen launch`            | Launch line from the installed mods; `--save service\|sh\|bat\|ps1` writes it       |
| `dzgen <command> --help`  | All options of a command                                                            |

```sh
dzgen guid 76561190000000001 --add --comment "Player"
dzgen dnc 2h 30min --write
dzgen trader ce_mortys_weapons --dry-run
dzgen eco 5x
dzgen eco 3x --include "ce_mmg*"
dzgen launch --save service
```

- Trade systems: Expansion Market, Trader and TraderPlus, detected in `profiles/`
- Prices follow the economy: the more often an item spawns, the cheaper it is
- `dzgen eco` applies to all types sources, `--exclude` and `--include` narrow it down; each source keeps its own factor
- `dzgen eco` keeps all original values in one file, `dzgen_eco.bak` in the server directory; `1x` deletes it
- Languages: English and German, `--lang en|de`

## Development

| Command                    | Result                    |
|----------------------------|---------------------------|
| `cmake --workflow dev`     | `build/debug/dzgen`       |
| `cmake --workflow release` | `build/release/dzgen`     |
| `cmake --workflow test`    | builds and runs the tests |

## License

[MIT](LICENSE)