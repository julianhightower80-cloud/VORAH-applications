# Lumen Drift

An original top-down puzzle action game for Nintendo 3DS homebrew.

Recover 8 light shards from a shifting moon-ship while avoiding drones. You have
three hull points, and the ship layout changes after every shard is collected.

## Controls

- **D-pad:** Move
- **A:** Start or restart
- **Start:** Exit
- **Touch the bottom screen:** Restart after a run ends

## Build

The project uses devkitPro and `libctru`.

```sh
make
```

This produces `lumen-drift.3dsx`, `lumen-drift.smdh`, and ELF files in `build/`.

A ready-to-copy `lumen-drift.3dsx` and its metadata file are included at the
repository root for direct use with 3DS homebrew loaders.

To build with Docker:

```sh
docker run --rm -v "$PWD:/src" -w /src devkitpro/devkitarm make
```

The GitHub Actions workflow in `.github/workflows/build.yml` also builds and
attaches the 3DS executable as a workflow artifact.
