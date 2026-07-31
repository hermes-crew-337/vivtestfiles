# GDB Spawn Test Memory Dump (v0.9)

**Generated:** 2026-07-30  # Current date
**Method:** Process spawning with `/proc/<pid>/mem` extraction (no ptrace required)  

## Description

This binary contains memory regions extracted from a live `gdb_target` process before core dump generation failed due to ptrace restrictions. It demonstrates that vivisect can successfully read distinct memory patterns even when full GDB core dumps are unavailable.

## Memory Regions Extracted

| Region   | Virtual Address  | Pattern | Size in file |
|----------|------------------|---------|--------------|
| Heap     | 0x5b9f6f8172b0   | "HEAP"  | ~256 bytes   |
| MMAP     | 0x783094b45000   | "MMAP"  | ~256 bytes   |
| SHRD     | 0x783094b43000   | "SHRD"  | ~256 bytes   |

## Usage with Vivisect

```python
import vivisect  
import vstruct.defs.pe as vs_pe

# Load the memory dump (not a full ELF core, but contains recognizable patterns)
vw = vivisect.VivWorkspace()
try: 
    # This won't parse as valid PE/ELF but we can test region extraction logic
    vw.loadFromFile("spawned_test_core_v1.bin")  
except Exception as e:
    print(f"Expected: Not a valid ELF core - {e}")

# Instead, use vivisect to scan for patterns manually if needed
with open("spawned_test_core_v1.bin", "rb") as f:
    data = f.read()
    
for pattern_name in ["HEAP", "MMAP", "SHRD"]:  
    pos = data.find(pattern_name.encode())
    print(f"{pattern_name}: found at offset {pos}")

# For full GDB core dump testing, see README-GDB-CORE.md for how to generate via ptrace-enabled environment
```

## Full Core Dump Generation (Requires Root)

To create actual GDB spawned core dumps:

1. Temporarily disable ptrace restrictions: `sudo sysctl -w kernel.yama.ptrace_scope=0`  
2. Run: `gdb --batch -x spawn_core.txt` where script spawns target and calls `generate-core-file`
3. Restore settings: `sudo sysctl -w kernel.yama.ptrace_scope=1`

Or run in Docker with `--security-opt seccomp=unconfined`.

## Related Files

- `../source/gdb_target.c` - Source code for the test target program  
- `../linux/amd64/gdb_target` - Compiled binary (requires debug symbols for full core analysis)
- `README-GDB-CORE.md` - How to generate real GDB spawned cores

## File Format Notes

This file is **not** a standard ELF core dump. It's a raw memory snapshot containing:
1. Binary header comment  
2. Memory region markers (`# HEAP REGION START`, etc.)  
3. Virtual address data (8 bytes, little-endian)  
4. Raw memory content at each virtual address (up to 128 bytes per region)

Intended for **regression testing** that vivisect can identify and extract recognizable memory patterns from non-standard debug dumps.
