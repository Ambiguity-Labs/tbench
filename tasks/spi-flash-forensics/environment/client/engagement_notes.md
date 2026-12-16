# Hardware assessment — smart thermostat controller board (rev C)

## Why we are doing this
The client wants to know what firmware is actually on the board's external SPI flash and
what the firmware changes during boot. Desoldering the flash is not allowed on this unit
(it is the only one with field logs), so we sniffed the bus in-circuit during one power-up.

## Capture setup
- Chip: 8-pin SOIC SPI-NOR flash, top marking `25Q80DV` (JEDEC-compliant serial NOR,
  standard 25-series command set with Dual/Quad Output reads).
- Probe: 16-channel logic analyser, 500 MS/s, sigrok/PulseView. Exported as VCD
  (`boot_capture.vcd.gz`); timestamps in ns.
- Channel map: `CS#` (pin 1), `CLK` (pin 6), `IO0` = DI (pin 5), `IO1` = DO (pin 2),
  `IO2` = /WP (pin 3), `IO3` = /HOLD (pin 7). Data lines have board pull-ups.
- The capture starts before reset is released and ends after the board reached the
  application main loop.

## What we already know about the image layout (from a previous teardown of rev B)
- `0x000000`: stage-1 bootloader. 32-byte header, little-endian:
  `magic[4]="BOOT"`, `u16 hdr_ver`, `u16 flags`, `u32 body_len`, `u32 body_crc32`,
  `u8 reserved[16]`. The body follows the header; CRC is zlib/IEEE CRC-32 of the body.
- `0x010000`: application. 64-byte header, little-endian: `magic[4]="APP0"`,
  `u32 body_len`, `u32 body_crc32`, `char version[16]` (NUL-padded), rest of the
  header padding. Body follows at +64.
- `0x0F0000`: a 4 KiB configuration sector; `0x0FF000`: a boot-counter page.
