# UEFI-Beryl (Lenovo Legion Y900 11 / TB711FU / MT6991)

Seeded from `neilxie222/UEFI-Turner` (itself based on `localhosts-A/UEFI-Dali`).

- Board package: `Platforms/Lenovo/berylPkg` (fresh GUIDs)
- Verified TB711FU static DTB fixes: `GPIO60 = 114 (Volume Down)`, `mt6363keys/home = 115 (Volume Up)`
- Natural panel geometry: `2560 x 3840` (verify pitch/FB_BASE/FB_SIZE against live 2.0.10.171 FDT before flashing!)
- **SAFETY**: On this device, stock Android lives on **`_b` slot**; experiments MUST target **`boot_a` only**.
- CI workflow: `.github/workflows/beryl-uefi.yml` (`ubuntu-24.04`, host compile verification only).
