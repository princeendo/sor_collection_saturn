# Streets of Rage Collection for Sega Saturn

Research and development for bringing the original Mega Drive / Genesis *Streets
of Rage* trilogy to Sega Saturn using a *Sonic Jam*-style multi-executable
native SH-2 architecture (`LAUNCHER.BIN` + standalone native C ports for
*Streets of Rage* / *Bare Knuckle*, *Streets of Rage 2* / *Bare Knuckle II*,
and *Streets of Rage 3* / *Bare Knuckle III*) targeting stock 2 MiB Sega Saturn
hardware with optional 4 MiB RAM-cart caching. *Streets of Rage 4* is out of
scope. The [source catalog](references/README.md) identifies six retail
cartridge images.

**Showcase page:** <https://princeendo.github.io/sor_collection_saturn/>
(built from [`site/`](site/) via GitHub Pages).

See [docs/sonic_jam_master_plan.md](docs/sonic_jam_master_plan.md) for the
complete architectural blueprint and milestone plan.

## Development

Start with the [environment, task board and hardware package checks](docs/project_checks.md).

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

- [Building a bootable Saturn disc from your own cartridges](docs/building.md)
- [Master architecture and execution plan](docs/sonic_jam_master_plan.md)
- [Current state and milestones](TASKS.md) and [agent execution contracts](docs/agent_execution_plan.md)
- [Agent instructions](AGENTS.md) and [research protocol](docs/research_protocol.md)
- [Research log](research_log.md) and [confirmed findings](docs/discoveries.md)
- [Technical direction and lessons from the reference projects](docs/architecture.md)
- [Saturn emulator setup](docs/mednafen.md), [Genesis emulator setup](docs/genesis.md),
  and [hardware results](docs/hardware_acceptance.md)
- [Reference sources and tool provenance](docs/references.md)

The [MIT license](LICENSE) covers this repository's own code, documentation,
and the MIT-licensed tooling carried over from the sibling projects.
