# Streets of Rage Collection for Sega Saturn

Research and development for bringing the original Mega Drive / Genesis *Streets
of Rage* trilogy to Sega Saturn. The project covers *Streets of Rage* / *Bare
Knuckle*, *Streets of Rage 2* / *Bare Knuckle II*, and *Streets of Rage 3* /
*Bare Knuckle III*. *Streets of Rage 4* is out of scope. The [source catalog](references/README.md) identifies six retail cartridge
images. The proposed first baseline is the World release of the first game.
Regional coverage and collection packaging remain open.

The first Saturn milestone is a bootable test image using original synthetic
graphics and input. The repository currently provides a research workflow
and a source identification tool. The target is physical Sega Saturn hardware,
with emulation for development and regression testing.

## Development

Install [uv](https://docs.astral.sh/uv/) and use Python 3.12 or newer. Run these
commands from the repository root.

```sh
./setup_venv.sh
./invenv.sh pytest
./invenv.sh ruff check .
./invenv.sh ruff format --check .
./invenv.sh mypy
```

Store source dumps, firmware, and captured evidence under ignored `local/`
paths. Record a source file's identity without changing it. Replace the
example path and description with the actual file and release.

```sh
./invenv.sh python -m tools.disc.hash_source --json \
  --description "Title, region, revision" local/inputs/source.bin
```

## Project guides

- [Current state and milestones](TASKS.md)
- [Agent instructions](AGENTS.md) and [research protocol](docs/research_protocol.md)
- [Research log](research_log.md) and [confirmed findings](docs/discoveries.md)
- [Technical direction and lessons from the reference projects](docs/architecture.md)
- [Saturn emulator setup](docs/mednafen.md), [Genesis emulator setup](docs/genesis.md),
  and [hardware results](docs/hardware_acceptance.md)
- [Reference sources and tool provenance](docs/references.md)

The [MIT license](LICENSE) covers this repository's own code, documentation,
and the MIT-licensed tooling carried over from the sibling projects.
