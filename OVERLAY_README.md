# TB711FU (beryl) UEFI overlay — GENERATED FROM UEFI-Turner

> **CRITICAL SAFETY**: On this owner's TB711FU (`ZUXOS_2.0.10.171`, `MT8799_8+128_26`),
> **stock Android lives on slot `_b`**. Future boot tests MUST target **`boot_a` only**.
> Never flash `boot_b`, `init_boot_b`, `vendor_boot_b`, `lk_a`, or `lk_b`.

## Before flashing (after tomorrow's unlock + Root + backup)

1. Run `python tools/beryl/check_live_fdt.py backups/<dir>/meta/live.fdt`.
2. Update `BERYL_FB_BASE`, `BERYL_FB_SIZE`, `BERYL_PSTORE_BASE`, `BERYL_PSTORE_SIZE`,
   and `FB_WIDTH` / `FB_HEIGHT` orientation from the real `2.0.10.171` `live.fdt`.
3. Apply this overlay on top of a fork of `localhosts-A/UEFI-Dali` (or `neilxie222/UEFI-Turner`)
   and run `.github/workflows/beryl-uefi.yml` on GitHub Actions (`ubuntu-24.04`).
4. On first UEFI boot, verify volume-up/volume-down/power `TOPSTATUS` bits in the log.
