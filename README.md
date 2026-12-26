# Mori Core

The Mori session and its system services: the daemon that owns the session, the accounts, appearance, audio, power, time and network helpers, the policykit bridge, and the screen recorder. The settings application and the display manager talk to these services over D-Bus; nothing in a Mori session works without them.

## Dependencies

cutefish-toolkit, the display client of cutefish-framework, libsystemd, ICU,
Fontconfig, Wayland development libraries and wayland-protocols (>= 1.39).
The screen recorder also needs FFmpeg, libva, libdrm, GBM and PipeWire; the
tests need GoogleTest.

## Build

```shell
mkdir build
cd build
cmake -DCMAKE_INSTALL_PREFIX:PATH=/usr ..
make
```

## Install

```shell
sudo make install
```

Install `cutefish-compositor` and `cutefish-filemanager` as well, then select
`Mori OS (Wayland)` in the display manager.

## License

BSD-3-Clause; see [LICENSE](LICENSE).

## Part of Mori OS

Mori OS is a personal Linux distribution for people at home on a Mac. Its desktop
is derived from the [Cutefish](https://github.com/cutefishos) desktop, and this
repository is Mori's copy of
[`cutefishos/cutefish-core`](https://github.com/cutefishos/cutefish-core).

**Naming.** Its D-Bus services keep the names they were written with (`org.cutefish.accounts`, `org.cutefish.appearance`, and the rest). Every client in the desktop and every third-party program built against them addresses those names, so they are the interface, not the brand.

**Provenance.** No commit was rewritten and no licence header was changed during
the migration, so `git log` and `git blame` in this repository still name the
original authors. The licence terms of each component and the record of what Mori
is built on live in
[`mori-os`](https://github.com/Morii-OS/mori-os) — see
[docs/architecture.md](https://github.com/Morii-OS/mori-os/blob/main/docs/architecture.md)
for how the pieces fit.

**Build.** This repository is compiled and tested by Mori's own continuous
integration, the reusable workflows in
[`Morii-OS/.github`](https://github.com/Morii-OS/.github), against Mori sources on
every push and pull request.

**Status.** Mori CI builds it and runs its 31 tests on every push and pull request. Mori publishes no download yet - no APT repository, no signing key of its own, no ISO to install from - so the way to use it is to build it from source.

**Contributing.** [How to send a change](https://github.com/Morii-OS/.github/blob/main/CONTRIBUTING.md) - [build guide](https://github.com/Morii-OS/mori-os/blob/main/docs/building.md) - [where to ask](https://github.com/Morii-OS/.github/blob/main/SUPPORT.md)
