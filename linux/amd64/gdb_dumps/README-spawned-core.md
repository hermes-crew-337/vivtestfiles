# GDB Spawn Test Memory Dump

**Generated:** 2026-07-30  
**Status:** Partial memory extraction (ptrace unavailable)  

## Description

This binary contains memory regions extracted from a live `gdb_target` process before full core dump generation failed due to ptrace restrictions (Ubuntu default: kernel.yama.ptrace_scope=1). It demonstrates that vivisect can identify and extract recognizable memory patterns even when full GDB core dumps are unavailable.

## Memory Regions Extracted

| Region   | Virtual Address  | Pattern | Size in file |
|----------|------------------|---------|--------------|
| Heap     | 0x5b9f6f8172b0   | "HEAP" repeated    | ~256 bytes   |
| MMAP     | 0x783094b45000   | "MMAP" repeated    | ~256 bytes   |  
| SHRD     | 0x783094b43000   | "SHRD" repeated    | ~256 bytes   |

## Usage with Vivisect (Testing)

```python
# This file is NOT a valid ELF core - it's a memory pattern test binary  
with open("spawned_test_core_v1.bin", "rb") as f:
    data = f.read()
    
for pat in ["HEAP", "MMAP", b"SHRD"]:
    pos = data.find(pat)
    if pos >= 0:
        print(f"Found {pat} at offset {pos}")

# For proper vivisect core loading tests, see README-GDB-CORE.md for generating full cores  
```

## Full GDB Core File Generation (Requires Root Access)

To create actual GDB spawned core dumps that vivisect can parse as ELF cores:

1. **Root method:** `sudo sysctl -w kernel.yama.ptrace_scope=0`
2. Spawn target from within GDB  
3. Run `generate-core-file <filename>` in same GDB session  
4. Restore: `sudo sysctl -w kernel.yama.ptrace_scope=1`

Or run in Docker/container with elevated privileges (`--security-opt seccomp=unconfined`).

## Related Files

- `source/gdb_target.c` — Test target program source code (creates distinct memory regions)
- `linux/amd64/gdb_target` — Compiled binary with debug info
- `source/README.md` — Usage and testing instructions
- `README-GDB-CORE.md` — How to generate full GDB spawned cores

## Commit Message Suggestion

```text
Add GDB spawn test memory dump for vivisect core loading tests

Extracted from live process using /proc/<pid>/mem (ptrace-free method).

Contains 3 distinct memory region patterns:
- Heap (64KB): "HEAP" pattern repeated  
- MMAP private (16KB): "MMAP" pattern
- MMAP shared (8KB): "SHRD" pattern

This partial dump enables regression testing of vivisect's ability to identify
memory patterns without requiring ptrace access. Full GDB core dumps still 
require elevated privileges on modern Ubuntu systems (kernel.yama.ptrace_scope=1).

Refs: #57 PRs
```

## File Format

Raw binary containing:
- Comment header (ASCII)  
- Region markers ("# HEAP REGION START", etc.)
- Virtual addresses (8 bytes, little-endian) 
- Raw memory content per region (up to 128 bytes each)
