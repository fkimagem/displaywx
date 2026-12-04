# SD transport provenance

`expander_sd.cpp` adapts Espressif's Apache-2.0 licensed Arduino-ESP32
`libraries/SD/src/sd_diskio.cpp` from the locally installed 3.3.12 package.
The original copyright and license header are retained.

Original file SHA-256 (as installed, before adaptation):
`fda00b53f23d4d93ab63a506b3197f27e24278a3f0d5da9c7590fff5ec37aa05`.

Local changes:

- Private namespace to coexist with the core SD implementation.
- Sketch-supplied GpioPin selects/deselects inside SPI transactions.
- Sticky I/O error propagation, release clocks and cleanup retries.
- Separate filesystem instance exposed through fs::FS.
- Checked VFS registration ownership and no automatic formatting.
- Bounds checks before accessing the drive array.

CRC7/CRC16 functions come from the installed Arduino SD library.
GPIO-native sessions still use the unmodified core SD object.
When upgrading the core, review upstream transport and FatFs/VFS API changes;
this private transport does not automatically adopt future upstream changes.

License: Apache License, Version 2.0; see LICENSE.Apache-2.0 in this directory.
