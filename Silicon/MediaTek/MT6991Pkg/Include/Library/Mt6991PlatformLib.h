// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include <Uefi.h>
#include <Library/MemoryMapLib.h>

// Beryl diagnostic layout; host preflight checks FD/stack before boot. SEC checks
// the incoming FDT again before copying it or allocating the DXE heap.
// Keep in sync with Resources/Configs/beryl.toml and BootShim/BerylShim.S.
#define BERYL_FD_BASE        0xC1000000ULL
#define BERYL_FD_SIZE        0x04000000ULL
#define BERYL_STACK_BASE     0xC5000000ULL
#define BERYL_STACK_SIZE     0x00040000ULL
#define BERYL_FDT_BASE       0xC5080000ULL
#define BERYL_FDT_SIZE       0x00100000ULL
#define BERYL_HEAP_BASE      0xC5200000ULL
#define BERYL_HEAP_SIZE      0x08000000ULL
// Verified on TB711FU ZUXOS 2.5.11.157 live.fdt (/reserved-memory/mblock-2-pstore & cmdline).
#define BERYL_PSTORE_BASE    0xAEC00000ULL
#define BERYL_PSTORE_SIZE    0x00310000ULL
// Verified ramoops layout: 0x310000 - console(2M) - pmsg(1M) - ftrace(4K) = 0xF000 records.
#define BERYL_CONSOLE_BASE   (BERYL_PSTORE_BASE + 0xF000)
#define BERYL_CONSOLE_SIZE   0x00200000U
// Verified on TB711FU ZUXOS 2.5.11.157 live.fdt (mblock-14-framebuffer & atag,videolfb).
#define BERYL_FB_BASE        0xF8F70000ULL
#define BERYL_FB_SIZE        0x07080000ULL
#define BERYL_GPIO_BASE      0x1002D000ULL
#define BERYL_WDT_BASE       0x1C010000ULL
#define BERYL_PMIF_BASE      0x1C01A000ULL

EFI_STATUS Mt6991PlatformInitialize (IN UINTN BootFdt);
VOID Mt6991GetMemoryMap (OUT EFI_MEMORY_REGION_DESCRIPTOR **Map, OUT UINT8 *Count);
VOID Mt6991LogRegisters (VOID);
VOID Mt6991Reset (VOID);
VOID Mt6991WarmReset (VOID);
EFI_STATUS Mt6991PrepareFastbootRecovery (
  IN CONST VOID *Fdt,
  IN UINT32 TimeoutSeconds,
  IN CONST CHAR8 *RunToken
  );
