// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
VOID BerylPmicKeysInitialize (CONST VOID *Fdt);
EFI_STATUS BerylPmicKeysPoll (UINT64 Now, UINT8 *Raw);
