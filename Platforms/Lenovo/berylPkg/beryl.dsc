# SPDX-License-Identifier: BSD-2-Clause-Patent
[Defines]
  PLATFORM_NAME = beryl
  PLATFORM_GUID = 0C3B3BA4-DC12-4DEE-B999-362B64BFAFBA
  PLATFORM_VERSION = 0.1
  DSC_SPECIFICATION = 0x00010005
  OUTPUT_DIRECTORY = Build/berylPkg
  SUPPORTED_ARCHITECTURES = AARCH64
  BUILD_TARGETS = RELEASE|DEBUG
  SKUID_IDENTIFIER = DEFAULT
  FLASH_DEFINITION = berylPkg/beryl.fdf
  USE_CUSTOM_DISPLAY_DRIVER = 1

!include MT6991Pkg/MT6991Pkg.dsc.inc

[LibraryClasses]
  # Keep event waits polling until MT6991 WFI wakeup is validated separately.
  CpuLib|berylPkg/Library/PollingCpuLib/PollingCpuLib.inf
  KeypadDeviceLib|berylPkg/Library/KeypadDeviceLib/KeypadDeviceLib.inf
  UniXNULib|UniXNUPkg/Library/UniXNULib/UniXNULib.inf

[PcdsFixedAtBuild]
  gUniXNUPkgTokenSpaceGuid.PcdUniXNUDebugLevel|0x2
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0xC5000000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Lenovo"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"REDMI K Pad"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"beryl"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"25079RPDCC"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"beryl"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosProcessorModel|"MediaTek Dimensity 9400+"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosProcessorPartNumber|"MT6991"

[Components]
  berylPkg/Drivers/PayloadDxe/PayloadDxe.inf
  DarwinBootPkg/Driver/DarwinBoot.inf
  UniXNUPkg/Application/UniXNU/UniXNU.inf
  UniXNUPkg/Driver/UniXNUDxe/UniXNUDxe.inf
  berylPkg/Drivers/DisplayDxe/DisplayDxe.inf
  SiliciumPkg/Drivers/KeypadDeviceDxe/KeypadDeviceDxe.inf
  SiliciumPkg/Drivers/KeypadDxe/KeypadDxe.inf
  berylPkg/Drivers/DiagnosticBdsDxe/DiagnosticBdsDxe.inf
