# Blamco Filter (Reason Rack Extension)

Source code for **Blamco Filter**, a Rack Extension for Reason by [Blamsoft, Inc.](https://blamsoft.com), released under the MIT license.

> Blamco Filter is a classic high/low cut filter based on a vintage equalizer hardware unit circuit. It features stepped frequency settings just like the legendary device it emulates.
>
> (From the user manual.)

- Product ID: `com.blamsoft.BHLF` (from `HLF/RackExtension/info.lua`)
- Version string in `info.lua`: `1.0.1d2`
- Platform: Reason Rack Extension (built with the Reason Studios RE SDK)

## License

The code in this repository is released under the [MIT License](LICENSE).

## The Reason Studios RE SDK is not included

This repository does **not** contain the Reason Studios Rack Extension (Jukebox) SDK. To build this project you must download the SDK separately from Reason Studios and use it under the Reason Studios SDK license agreement. Source files `#include` SDK headers such as `Jukebox.h`, which come from that SDK.

## Repository layout

The layout mirrors Blamsoft's internal source tree, so the relative paths inside the build scripts keep working.

```
HLF/RackExtension/   Rack Extension source, build scripts and Lua definitions
HLF/Manual/          user manual (PDF)
```

## Building

This section only describes the build files that are in this repository. See the Reason Studios SDK documentation for how the SDK's build tools work.

1. Download the Reason Studios RE SDK from Reason Studios.
2. `HLF/RackExtension/build45.py` sets `JUKEBOX_SDK_DIR = "../../SDK4"`. Relative to `HLF/RackExtension/`, that points to a folder named `SDK4` at the root of this repository. Put the SDK there (the folder is ignored by git), or edit that line to point at your SDK.
3. `build45.py` imports the SDK's build tool from `<SDK dir>/Tools/Build` and runs it with the arguments you give it.
4. A `Makefile` is included in `HLF/RackExtension/`.

## What is not in this repository

- The Reason Studios RE SDK, including SDK headers and libraries, the Jukebox SDK build tools and the RE2D tools.
- The GUI resource files under `RackExtension/GUI/resources/` (3D models, materials, scene graphs and textures), other than the Lua GUI scripts. Many of these are standard Reason Studios GUI assets, so they were left out. This repository therefore does not contain everything needed to produce a finished, installable device.
- Binary build output, source art (Photoshop and Illustrator files), demo songs, tutorials, and business documents.

## Support and contributions

This code is published as-is, without warranty (see [LICENSE](LICENSE)). Questions: https://blamsoft.com
