// SPDX-License-Identifier: BSD-2-Clause-Patent
#pragma once
#include "MemoryWindow.h"
#ifndef BERYL_MEMORY_TRACE
#define BERYL_MEMORY_TRACE(Message) do { } while (0)
#endif
#ifndef BERYL_MEMORY_NODE_TRACE
#define BERYL_MEMORY_NODE_TRACE(Node, Count) do { } while (0)
#endif

// FdtParentOffset rescans the structure block from its root. Keep known
// parents during subtree walks: SEC has not enabled its data cache yet.
#define BERYL_FDT_MAX_DEPTH 64
STATIC BOOLEAN BerylIdentityBus (CONST VOID *Fdt, INT32 Node) {
  INT32 Length;
  return FdtGetProp (Fdt, Node, "ranges", &Length) == NULL || Length == 0;
}

STATIC BOOLEAN BerylIdentityAncestors (CONST VOID *Fdt, INT32 Node) {
  for (; Node >= 0; Node = FdtParentOffset (Fdt, Node)) {
    if (!BerylIdentityBus (Fdt, Node)) { return FALSE; }
  }
  return TRUE;
}

STATIC UINT64 BerylFdtCells (CONST UINT32 *P, INT32 Count) {
  UINT64 Value = 0;
  for (INT32 I = 0; I < Count; I++) { Value = (Value << 32) | Fdt32ToCpu (P[I]); }
  return Value;
}

STATIC BOOLEAN BerylAddNodeRanges (
  CONST VOID *Fdt, INT32 Node, INT32 Parent,
  BERYL_RAM_RANGE *Ranges, UINTN *Count, UINTN Capacity
  ) {
  INT32 Length;
  INT32 Ac = FdtAddressCells (Fdt, Parent), Sc = FdtSizeCells (Fdt, Parent);
  CONST UINT32 *Reg = FdtGetProp (Fdt, Node, "reg", &Length);
  if (Reg == NULL) { return TRUE; } // Dynamic requests are placed in the second pass.
  if (Ac < 1 || Ac > 2 || Sc < 1 || Sc > 2 || Length <= 0 || Length % (4 * (Ac + Sc))) { return FALSE; }
  for (INT32 I = 0; I < Length / 4; I += Ac + Sc) {
    if (!BerylAddRange (Ranges, Count, Capacity, BerylFdtCells (Reg + I, Ac), BerylFdtCells (Reg + I + Ac, Sc))) { return FALSE; }
  }
  return TRUE;
}

STATIC BOOLEAN BerylReserveDynamicPool (
  CONST VOID *Fdt, INT32 Node, INT32 Parent, CONST BERYL_RAM_RANGE *Banks, UINTN BankCount,
  BERYL_RAM_RANGE *Blocked, UINTN *BlockedCount, UINTN Capacity
  ) {
  INT32 Length;
  INT32 Ac = FdtAddressCells (Fdt, Parent), Sc = FdtSizeCells (Fdt, Parent);
  CONST UINT32 *Property = FdtGetProp (Fdt, Node, "reg", &Length);
  BERYL_RAM_RANGE Allowed[16], PoolBanks[64];
  UINTN AllowedCount = 0, PoolBankCount = 0;
  UINT64 Bytes, Alignment = 0x1000, Base, Available;
  if (Property != NULL) { return TRUE; }
  Property = FdtGetProp (Fdt, Node, "size", &Length);
  if (Property == NULL) {
    return FdtGetProp (Fdt, Node, "alloc-ranges", &Length) == NULL;
  }
  if (Sc < 1 || Sc > 2 || Ac < 1 || Ac > 2 || Length != 4 * Sc) { return FALSE; }
  Bytes = BerylFdtCells (Property, Sc);
  if (Bytes == 0 || Bytes > 0x100000000ULL - 0xFFF) { return FALSE; }
  Bytes = (Bytes + 0xFFF) & ~0xFFFULL;
  Property = FdtGetProp (Fdt, Node, "alignment", &Length);
  if (Property != NULL) {
    if (Length != 4 * Sc) { return FALSE; }
    Alignment = BerylFdtCells (Property, Sc);
    if (Alignment == 0 || (Alignment & (Alignment - 1))) { return FALSE; }
    if (Alignment < 0x1000) { Alignment = 0x1000; }
  }
  Property = FdtGetProp (Fdt, Node, "alloc-ranges", &Length);
  if (Property == NULL) {
    for (UINTN I = 0; I < BankCount; I++) {
      if (!BerylAddRange (Allowed, &AllowedCount, ARRAY_SIZE (Allowed), Banks[I].Base, Banks[I].End - Banks[I].Base)) { return FALSE; }
    }
  } else {
    if (Length <= 0 || Length % (4 * (Ac + Sc))) { return FALSE; }
    for (INT32 I = 0; I < Length / 4; I += Ac + Sc) {
      if (!BerylAddRange (Allowed, &AllowedCount, ARRAY_SIZE (Allowed),
          BerylFdtCells (Property + I, Ac), BerylFdtCells (Property + I + Ac, Sc))) { return FALSE; }
    }
  }
  for (UINTN I = 0; I < BankCount; I++) {
    for (UINTN J = 0; J < AllowedCount; J++) {
      UINT64 Lo = Banks[I].Base > Allowed[J].Base ? Banks[I].Base : Allowed[J].Base;
      UINT64 End = Banks[I].End < Allowed[J].End ? Banks[I].End : Allowed[J].End;
      if (End > Lo && !BerylAddRange (PoolBanks, &PoolBankCount, ARRAY_SIZE (PoolBanks), Lo, End - Lo)) { return FALSE; }
    }
  }
  if (!BerylFindGap (PoolBanks, PoolBankCount, Blocked, *BlockedCount, Alignment, Bytes, &Base, &Available)) { return FALSE; }
  return BerylAddRange (Blocked, BlockedCount, Capacity, Base, Bytes);
}

// Parse the incoming LK FDT before adding any new memory HOB. Fixed contains
// all existing firmware, stack, heap, log and framebuffer allocations.
STATIC BOOLEAN BerylWindowFromFdt (
  CONST VOID *Fdt, UINT64 BootFdt, CONST BERYL_RAM_RANGE *Fixed, UINTN FixedCount,
  UINT64 *Base, UINT64 *Size, UINTN *Exclusions
  ) {
  BERYL_RAM_RANGE Banks[16], Blocked[256];
  UINTN BankCount = 0, BlockedCount = 0;
  UINT64 Lo, Bytes;
  INT32 Node, Depth, Length, Reserved;
  INT32 Parents[BERYL_FDT_MAX_DEPTH];
  UINTN Visited = 0;
  CONST UINT32 *Property;
  if (FdtCheckHeader (Fdt) || !BerylIdentityBus (Fdt, 0) ||
      !BerylAddNodeRanges (Fdt, FdtPathOffset (Fdt, "/memory"), 0,
      Banks, &BankCount, ARRAY_SIZE (Banks)) || BankCount == 0) { return FALSE; }
  BERYL_MEMORY_TRACE ("banks");
  for (UINTN I = 0; I < FixedCount; I++) {
    if (Fixed[I].End < Fixed[I].Base || !BerylAddRange (Blocked, &BlockedCount,
        ARRAY_SIZE (Blocked), Fixed[I].Base, Fixed[I].End - Fixed[I].Base)) { return FALSE; }
  }
  if (!BerylAddRange (Blocked, &BlockedCount, ARRAY_SIZE (Blocked), BootFdt, FdtTotalSize (Fdt))) { return FALSE; }
  INTN ReserveCount = FdtGetNumberOfReserveMapEntries (Fdt);
  if (ReserveCount < 0) { return FALSE; }
  for (INTN I = 0; I < ReserveCount; I++) {
    if (FdtGetReserveMapEntry (Fdt, I, &Lo, &Bytes) ||
        !BerylAddRange (Blocked, &BlockedCount, ARRAY_SIZE (Blocked), Lo, Bytes)) { return FALSE; }
  }
  BERYL_MEMORY_TRACE ("static-reservations");
  Reserved = FdtPathOffset (Fdt, "/reserved-memory");
  if (Reserved < 0 || !BerylIdentityAncestors (Fdt, Reserved)) { return FALSE; }
  Depth = 0;
  Parents[0] = Reserved;
  for (Node = FdtNextNode (Fdt, Reserved, &Depth); Node >= 0 && Depth > 0; Node = FdtNextNode (Fdt, Node, &Depth)) {
    if (Depth >= BERYL_FDT_MAX_DEPTH || !BerylIdentityBus (Fdt, Parents[Depth - 1])) { return FALSE; }
    Parents[Depth] = Node;
    if (!BerylAddNodeRanges (Fdt, Node, Parents[Depth - 1], Blocked, &BlockedCount, ARRAY_SIZE (Blocked))) { return FALSE; }
    Visited++;
    if (Visited == 1 || (Visited & 7) == 0) { BERYL_MEMORY_NODE_TRACE (Node, Visited); }
  }
  BERYL_MEMORY_TRACE ("protected-regions");
  Depth = 0;
  for (Node = FdtNextNode (Fdt, -1, &Depth); Node >= 0; Node = FdtNextNode (Fdt, Node, &Depth)) {
    if (FdtStringListSearch (Fdt, Node, "compatible", "pkvm,protected-region") >= 0) {
      INT32 Parent = FdtParentOffset (Fdt, Node);
      if (FdtGetProp (Fdt, Node, "reg", &Length) == NULL ||
          !BerylIdentityAncestors (Fdt, Parent) ||
          !BerylAddNodeRanges (Fdt, Node, Parent, Blocked, &BlockedCount, ARRAY_SIZE (Blocked))) { return FALSE; }
    }
  }
  Node = FdtPathOffset (Fdt, "/chosen");
  Property = FdtGetProp (Fdt, Node, "linux,initrd-start", &Length);
  if (Property != NULL) {
    if (Length != 4 && Length != 8) { return FALSE; }
    Lo = BerylFdtCells (Property, Length / 4);
    Property = FdtGetProp (Fdt, Node, "linux,initrd-end", &Length);
    if (Property == NULL || (Length != 4 && Length != 8)) { return FALSE; }
    Bytes = BerylFdtCells (Property, Length / 4);
    if (Bytes < Lo || !BerylAddRange (Blocked, &BlockedCount, ARRAY_SIZE (Blocked), Lo, Bytes - Lo)) { return FALSE; }
  } else if (FdtGetProp (Fdt, Node, "linux,initrd-end", &Length) != NULL) {
    return FALSE;
  }
  // Honor size-only Linux pool requests without starting their consumers.
  // The chosen placements stay excluded for this entire firmware/XNU boot.
  Depth = 0;
  Parents[0] = Reserved;
  BERYL_MEMORY_TRACE ("dynamic-pools");
  for (Node = FdtNextNode (Fdt, Reserved, &Depth); Node >= 0 && Depth > 0; Node = FdtNextNode (Fdt, Node, &Depth)) {
    if (Depth >= BERYL_FDT_MAX_DEPTH) { return FALSE; }
    Parents[Depth] = Node;
    if (!BerylReserveDynamicPool (Fdt, Node, Parents[Depth - 1], Banks, BankCount, Blocked, &BlockedCount, ARRAY_SIZE (Blocked))) { return FALSE; }
  }
  BERYL_MEMORY_TRACE ("choose-gap");
  *Exclusions = BlockedCount;
  return BerylChooseWindow (Banks, BankCount, Blocked, BlockedCount, Base, Size);
}
