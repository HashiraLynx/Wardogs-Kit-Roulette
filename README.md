# Wardogs Kit Roulette

Unofficial community challenge and loadout generator for the WARDOGS video game. Not affiliated with BULKHEAD or Team17.

## Download

[Latest release](https://github.com/HashiraLynx/Wardogs-Kit-Roulette/releases/latest)

- `Wardogs_Kit_Downloader.exe`: standalone Windows 10/11 x64 downloader. Select the directory containing the existing randomizer (or use the default), check for updates, close Kit Roulette, and select Download & install. Keeps the randomizer's settings and catalog files.
- `Wardogs_Kit_Roulette.exe`: portable, offline randomizer. You can also install or update it manually.
- `Wardogs_Release.txt`: the release manifest consumed by the downloader.

## Features

- $4,000–$50,000 in-game budget, with a target of 98% utilization when feasible.
- None / Mixed / Full attachment presets, compatible magazines and ammo.
- Editable in-game equipment catalog and per-weapon exclusions.
- Red, Green and Blue team challenges and customizable colors.
- Explicit empty slots; included internal magazines/chambers are identified.

The catalog is a community-reported Season 3 snapshot; always verify current in-game prices and progression.

## Security and platform

The binaries are unsigned Windows x64 builds. The downloader fetches only this repository's versioned releases, checks SHA-256 and byte size, preserves the Internet-origin marker, and does not automatically run the downloaded app. Checksums are not a safety or publisher-signing guarantee. Keep Microsoft Defender and SmartScreen enabled. If Windows reports a detection, stop and request review rather than bypassing security.

The app and update workflow have been tested with native Linux engine tests and mocked Win32 behavior. Native Windows UI and live downloading/installing have not yet been verified on Windows.

## Source and tests

- `app/`: randomizer C source, built-in catalog, build scripts, tests.
- `downloader/`: downloader C source, manifest parsing, build script, mocked update tests.
- `release/`: packaged first release, manifest, and publication instructions.

On Linux with GCC, Python 3, PE-enabled GNU binutils and OpenSSL development libraries:

```sh
bash app/test.sh
bash downloader/test.sh
bash app/build_windows.sh
bash downloader/build_windows.sh
```

Use the published assets to download. Do not commit any user-specific saved catalog, settings, or access credentials.

## Release contract

Publish a normal GitHub release tagged `vMAJOR.MINOR.PATCH`, with the exact asset names `Wardogs_Kit_Roulette.exe` and `Wardogs_Release.txt`. The manifest must match the version, SHA-256 and byte size of the executable; see `release/PUBLISH_README.txt`. Include the downloader and source ZIP for users. Do not overwrite an existing version tag with different binaries.
