<p align="center">
  <img src=".github/assets/ps4debug-ng.svg" alt="ps4debug-NG - PlayStation 4 Debugger Payload" width="100%">
</p>

<p align="center">
  <a href="https://github.com/Pharaoh2k/ps4debug-NG/releases/latest"><img src="https://img.shields.io/github/v/release/Pharaoh2k/ps4debug-NG?style=for-the-badge&color=38bdf8&labelColor=0a192a" alt="Latest release"></a>
  <a href="#supported-firmwares"><img src="https://img.shields.io/badge/PS4_FW-5.05_to_14.05-2dd4bf?style=for-the-badge&labelColor=0a192a" alt="Supported PS4 firmware 5.05 to 14.05"></a>
  <a href="PROTOCOL.md"><img src="https://img.shields.io/badge/Protocol-68_Commands-34d399?style=for-the-badge&labelColor=0a192a" alt="68 wire protocol commands"></a>
  <a href="LICENSE.txt"><img src="https://img.shields.io/badge/License-GPL--3.0-60a5fa?style=for-the-badge&labelColor=0a192a" alt="GPL-3.0 license"></a>
  <a href="https://discord.gg/7bjtgZf4PY"><img src="https://img.shields.io/badge/Discord-Team_Reaper-5865F2?style=for-the-badge&logo=discord&logoColor=white&labelColor=0a192a" alt="Team Reaper Discord"></a>
</p>

<p align="center">
  <strong>Next-generation debugger payload and companion kernel module for jailbroken PlayStation 4 consoles.</strong><br>
  Independent clean-room reimplementation of <code>ps4debug v1.1.19</code>, extended with AVX1 Turbo Scan, on-console Zydis &amp; Keystone, GoldHEN-safe syscalls, and Rest Mode survival.
</p>

<p align="center">
  <a href="https://github.com/Pharaoh2k/ps4debug-NG/releases/latest"><strong>Download</strong></a> &nbsp;/&nbsp;
  <a href="#quick-start">Quick Start</a> &nbsp;/&nbsp;
  <a href="#supported-firmwares">Firmwares</a> &nbsp;/&nbsp;
  <a href="#features">Features</a> &nbsp;/&nbsp;
  <a href="#architecture">Architecture</a> &nbsp;/&nbsp;
  <a href="#network-protocol">Protocol</a> &nbsp;/&nbsp;
  <a href="#building-from-source">Build</a> &nbsp;/&nbsp;
  <a href="https://github.com/Pharaoh2k/ps5debug-NG">PS5 Version</a> &nbsp;/&nbsp;
  <a href="https://github.com/Pharaoh2k/ps4debug-NG/issues/new/choose">Report an Issue</a>
</p>

---

**ps4debug-NG** is a high-performance debugger payload for jailbroken PlayStation 4 consoles. It bundles a userland TCP wire-protocol command server together with a companion kernel module, letting remote and on-console clients inspect and modify running processes, debug live threads, scan memory at DRAM bandwidth, disassemble or assemble x86-64 code on-console, and access kernel memory.

Feature parity and beyond with Ctn's `ps4debug v1.1.19`: every command, behavior, and firmware is supported so existing clients work without modification. Looking for the PlayStation 5 edition? See **[ps5debug-NG](https://github.com/Pharaoh2k/ps5debug-NG)**.

## At a Glance

| Capability | Summary |
| :--- | :--- |
| **41 Supported Firmwares** | Dedicated kernel patch routines across **5.05 to 14.05** (`5.xx` through `14.xx`); unsupported firmware is rejected cleanly before patching. |
| **GoldHEN / PS4-HEN Safe** | Installs its 6 kernel syscalls at slots **257-262** (verified `nosys` on every supported FW) instead of 107-112, eliminating load-order conflicts with GoldHEN / PS4-HEN plugins. |
| **Memory & Process Control** | Content-verified 64 KiB R/W, single-round-trip bulk write/freeze (`0xBDAACC04`), improved VM map listing, foreground app lookup (`0xBDDD0006`), and server-side RBP stack walk (`CMD_PROC_READ_STACK`). |
| **Userland Debugger** | `CMD_DEBUG_ATTACH`, 30 software breakpoints, 4 hardware DR0-DR3 watchpoints, thread stepping, GPR / FPU-YMM / DR / per-thread FS-GS base (`0xBDBB000E`/`0xBDBB000F`), and async interrupt channel (`:755`, 1184 B packets). |
| **Jaguar AVX1 Turbo Scan** | Opt-in capability-gated scanner (`0xBDAACC10`-`0xBDAACC17`) using Jaguar-safe dual 128-bit `PCMPEQD` SIMD (no AVX2 `#UD`), server-resident survivors, unknown-value snapshots, multi-segment scans, and page-table aliasing. |
| **On-Console Reversing** | Built-in **Zydis** x86-64 disassembler + deduplicated RIP-relative xrefs, built-in **Keystone** LLVM-MC assembler (`0xBDAA0024`), reusable RPC stub (`CMD_PROC_INTALL`), `CMD_PROC_CALL`, ELF loader, and `CR0.WP` kernel R/W. |
| **Offline & Rest Mode Ready** | Starts immediately on `127.0.0.1:744` without waiting for LAN, survives Rest Mode (suspend/resume) without reloading, and supports UDP `:1010` discovery (`0xFFFFAAAA`). |

---

## Quick Start

1. **Download** `ps4debug-ng.bin` from the [latest release](https://github.com/Pharaoh2k/ps4debug-NG/releases/latest).
2. **Send the payload** to your PS4's payload loader (for example, GoldHEN binloader on port `9090` or `9020`/`9021` depending on your jailbreak).
3. **Wait for the system notification** confirming the kernel module is installed and TCP port `744` is listening:

```text
ps4debug-NG v1.3.5
by Pharaoh2k
```

4. **Connect your client** to `<PS4_IP>:744` (or `127.0.0.1:744` for on-console clients), or auto-discover the console via UDP broadcast on port `1010` (`0xFFFFAAAA`).

> [!TIP]
> **Offline & Rest Mode behavior:** The server starts without waiting for a LAN IP and **survives Rest Mode (suspend/resume)** without needing to be reloaded. Connected clients see a clean disconnect on port `744` when entering Rest Mode and can simply reconnect after wake (an active debug attach session is torn down cleanly on disconnect). On a failed startup or wake transition, the server retries automatically after two seconds.

---

## Supported Firmwares

**41 firmware versions** across `5.05-14.05`, each with a dedicated kernel patch routine. Unsupported firmware is rejected before kernel patching or debugger installation. Clients can query the running firmware via `CMD_FW_VERSION`, which returns a `uint16_t` in `major*100 + minor` form (for example, `900` for `9.00`).

| Major | Point Releases Supported |
| :--- | :--- |
| **5.xx** | `5.05`, `5.07` |
| **6.xx** | `6.71`, `6.72` |
| **7.xx** | `7.00`, `7.02`, `7.50`, `7.51`, `7.55` |
| **8.xx** | `8.00`, `8.03`, `8.50`, `8.52` |
| **9.xx** | `9.00`, `9.03`, `9.04`, `9.50`, `9.51`, `9.60` |
| **10.xx** | `10.00`, `10.01`, `10.50`, `10.70`, `10.71` |
| **11.xx** | `11.00`, `11.02`, `11.50`, `11.52` |
| **12.xx** | `12.00`, `12.02`, `12.50`, `12.52` |
| **13.xx** | `13.00`, `13.02`, `13.04`, `13.50`, `13.52` |
| **14.xx** | `14.00`, `14.02`, `14.04`, `14.05` |

<details>
<summary><strong>Firmware 13.x &amp; 14.x Support Notes</strong></summary>

- **13.x (`13.00`, `13.02`, `13.04`, `13.50`, `13.52`):** Runs the full command set, including target worker-thread commands (`CMD_PROC_INTALL`, `CMD_PROC_CALL`, `CMD_PROC_ELF`, `CMD_PROC_ELF_RPC`), using sourced `libkernel.sprx` pthread symbol offsets in [kdebugger/source/proc.c](kdebugger/source/proc.c).
- **14.x (`14.00`, `14.02`, `14.04`, `14.05`):** Follows the same direct kernel SDK and 17-patch layout as `5.05-13.52`. `libkernel_web.sprx` uses its 14.x pthread entry points (`0x21530`, `0x770`, `0x15270`, `_thr_initial` `0x8E430`), while `libkernel.sprx` and `libkernel_sys.sprx` retain their 13.52 offsets, and all seven kernel data globals keep their 14.00 offsets (`allproc` `0x1B28538`, `sysents` `0x1102B70`, `disable_console_output` `0x1A47F90`).

</details>

---

## Features

### Core Subsystems

| Subsystem | Highlights |
| :--- | :--- |
| **Process & Memory** | Process enumeration (`p_comm` + PID), content-verified 64 KiB R/W (reports success only after exact readback), single-exchange bulk write/freeze (`0xBDAACC04`), improved VM map listing, metadata, foreground app (`0xBDDD0006` via `param.sfo`), server-side RBP stack walk (`CMD_PROC_READ_STACK`, up to 64 frames + 200 B code windows), `mprotect`, and allocate/free/hint-allocate. |
| **Live Debugger** | Single-target `CMD_DEBUG_ATTACH` with async interrupt side-channel (`:755`, 1184 B packets), 30 transparent `0xCC` software breakpoints, 4 hardware watchpoints (DR0-DR3, R/W/RW, 1/2/4/8 B), thread list/suspend/resume/single-step, full GPR (`__reg64`) + FPU/YMM (`savefpu_ymm`, 512 B) + debug registers (`__dbreg64`), per-thread FS/GS base (`0xBDBB000E` get / `0xBDBB000F` set), and whole-process continue/stop/halt. |
| **Code Execution & Kernel** | Reusable RPC trampoline with its own worker thread (`CMD_PROC_INTALL`), arbitrary function calls up to 6 SysV ABI args + `rax` return (`CMD_PROC_CALL`), ELF loading (`CMD_PROC_ELF`, `CMD_PROC_ELF_RPC`), kernel base lookup, and arbitrary kernel R/W (automatic `CR0.WP` toggle). |
| **Zydis & Keystone** | Built-in `-O3 -DNDEBUG` Zydis disassembler (`CMD_PROC_DISASM_REGION`, deduplicated `CMD_PROC_EXTRACT_CODE_XREFS`, `CMD_PROC_FIND_XREFS_TO`) and embedded ~4 MB static x86-64 Keystone LLVM-MC assembler (`0xBDAA0024`, Intel/AT&T/NASM/MASM/GAS syntax, pure userspace with no attach or auth required). |
| **Memory Scanning** | Auth-gated single-pass value scan (`CMD_PROC_SCAN`, 12 types x 13 compare modes), server-side iterative scan trio (`SCAN_START`/`SCAN_COUNT`/`SCAN_GET`), wildcard AOB (`CMD_PROC_SCAN_AOB`), region-parallel multi-pattern AOB (`CMD_PROC_SCAN_AOB_MULTI`), and the additive **Turbo Scan** family (`0xBDAACC10`-`0xBDAACC17`). |
| **System & Networking** | UTF-8 on-screen notifications (`sceSysUtilSendSystemNotificationWithText`), kernel console print (`dmesg`), console reboot, UDP `:1010` LAN discovery (`0xFFFFAAAA`), and non-blocking `TCP_NODELAY`/`SO_KEEPALIVE` 64 KiB transfer loop. |

> [!IMPORTANT]
> **GoldHEN / PS4-HEN Coexistence (Syscalls 257-262):** `kdebugger` installs its six custom syscalls at slots **257-262** (`syscalls.h`) rather than the legacy `ps4debug` 107-112 block. Because PS4-HEN and GoldHEN install their own plugin syscalls at 107-109, moving to 257-262 eliminates load-order collisions so allocation, RPC, ELF injection, and thread inspection keep working regardless of whether `ps4debug-NG` loads before or after HEN.

<details>
<summary><strong>Deep Dive: Turbo Scan Engine (v1.3+, Jaguar AVX1 &amp; capability-gated)</strong></summary>

The Turbo Scan family (`0xBDAACC10`-`0xBDAACC17`) runs alongside the unchanged classic, iterative, and AOB scanners. Clients probe `CMD_PROC_TURBOSCAN_CAPS` (`0xBDAACC10`, no auth required) and fall back cleanly when absent. All other `TURBOSCAN_*` commands require a prior `CMD_PROC_AUTH` handshake.

- **Jaguar-Safe SIMD Comparator (`TSE_SIMD_COMPARE`):** The PS4's AMD Jaguar CPU supports AVX1 (no AVX2), so the inner loop performs a 256-bit YMM load with a dual 128-bit `PCMPEQD` recombine, producing byte-identical results to the AVX2 path without raising `#UD`.
- **Server-Resident Survivors (`TSE_SERVER_RESIDENT`):** Keeps the survivor set in a per-connection server buffer across rescans, refreshing baselines for "since last scan" deltas and serving values via `CMD_PROC_TURBOSCAN_GET`.
- **Unknown-Initial-Value Snapshots (`TSE_SNAPSHOT`):** Server-side snapshots in RAM or spilled to `/data`/USB in 16 MiB chunks drive increased/decreased/changed narrowing. Drops all-zero slots by default (`TS_SNAPSHOT_INCLUDE_ZEROS` keeps them).
- **Multi-Segment Scans (`TSE_SNAPSHOT_SEGMENTS`):** Covers disjoint module/section selections in one session without reading unmapped gaps.
- **Snapshot Storage Tuning (`TSE_SNAPSHOT_CONFIG`, `CMD_PROC_TURBOSCAN_CONFIG`):** Configurable RAM spill threshold (default 512 MiB) and spill directory (default `/data`, or a faster USB mount).
- **Page-Table Aliasing (`TSE_ALIASING`, opt-in):** Maps target physical pages into server VA space via guarded PTE writes (`TS_USE_ALIASING`), automatically falling back to `mdbg` on any guard miss.
- **Parallel Compare (`TSE_PARALLEL_COMPARE`, opt-in):** Splits aliased exact-match streaming scans across worker threads for single-connection clients (`TS_PARALLEL_COMPARE`). Multi-connection clients should parallelize via connections instead.
- **Rescan Aliasing (`TSE_RESCAN_ALIASING`, opt-in):** Uses aliasing for contiguous/gap-bridged `COUNT` rescan windows (single-connection only).
- **Float Policy Offload (`TSE_FLOAT_POLICY`, `TSE_COMPACT_SIMPLE_SNAPSHOT`):** Enforces `TS_FLOAT_SIMPLE` (exponent-distance filtering) and `TS_FLOAT_EXACT` (IEEE equality) server-side across streaming starts, snapshots, and rescans, storing compact survivor records with optional First/Previous values for Simple snapshots instead of a dense bitmap.
- **Region Classify (`0xBDAACC16`):** Reports every readable region's cache attribute (uncached `PCD` leaf-PTE bit) and measured throughput so clients can optionally skip slow uncached regions.
- **Mid-Flight Cancel (`0xBDAACC17`):** Aborts long scans or snapshot builds from a second TCP connection (`snapshot_ok=0`).

</details>

<details>
<summary><strong>Deep Dive: Built-in Keystone Assembler (<code>0xBDAA0024</code>) &amp; Zydis Decoder</strong></summary>

- **Keystone x86-64 (`0xBDAA0024`):** Pure userspace, requires no attached process and no `CMD_PROC_AUTH`.
  - **Request:** `u64 base_addr; u32 ks_opt_syntax;` followed by assembly text (NUL not required). `ks_opt_syntax` defaults to Intel (`1`=Intel, `2`=AT&T, `3`=NASM, `4`=MASM, `5`=GAS).
  - **Response:** `CMD_SUCCESS` + `u32 byte_len; u32 insn_count;` + machine bytes, or `CMD_ERROR` + `u32 ks_errno; u32 msg_len;` + human-readable error.
- **Zydis Disassembler:** Compiled in decoder-only amalgamation mode (`ZYAN_NO_LIBC`, `-O3 -DNDEBUG`) exposing:
  - `CMD_PROC_DISASM_REGION` - packed 32-byte-per-instruction stream with control-flow, memory-operand, and RIP-relative metadata.
  - `CMD_PROC_EXTRACT_CODE_XREFS` - all resolved RIP-relative branch/call targets in a region, deduplicated.
  - `CMD_PROC_FIND_XREFS_TO` - filters instructions referencing a specific target address.

</details>

---

## Architecture

<p align="center">
  <img src=".github/assets/ps4debug-ng-arch.svg" alt="ps4debug-NG Three-Component Runtime Architecture" width="100%">
</p>

Three components packaged into one deployable payload:

| File | Size (approx.) | Role |
| :--- | :---: | :--- |
| `debugger.bin` | ~3.0 MB | Resident userland TCP command server (ports `744`/`755`/`1010`), including embedded Keystone assembler + Zydis disassembler. |
| `kdebugger.elf` | ~30 KB | Companion kernel module providing `sys_proc_*` and `sys_kern_*` syscalls at slots `257-262`. |
| `installer.bin` | ~3.1 MB | Self-extracting loader that applies FW kernel patches, loads `kdebugger.elf`, and launches `debugger.bin`. |
| **`ps4debug-ng.bin`** | **~3.1 MB** | **Single deliverable file sent to the PS4 payload loader.** |

---

## Network Protocol

### Ports

| Port | Protocol | Direction | Purpose |
| :--- | :--- | :--- | :--- |
| **`744`** | TCP | Client -> PS4 | Main wire-protocol command server |
| **`755`** | TCP | PS4 -> Client | Asynchronous debug interrupts (1184 B per packet) |
| **`1010`** | UDP | Bidirectional | LAN discovery beacon (`0xFFFFAAAA`) |

### Packet Format & Command Coverage

Every command begins with a 12-byte little-endian header:

```c
struct cmd_packet {
    uint32_t magic;      // 0xFFAABBCC
    uint32_t cmd;        // 0xBDAA..., 0xBDBB..., 0xBDCC..., 0xBDDD...
    uint32_t datalen;    // length of request body that follows
};
```

> [!NOTE]
> **Raw status words on PS4:** Most replies start with a `uint32_t` status word (`CMD_SUCCESS = 0x80000000`) sent **raw** (unlike PS5, PS4 does not bit-pair-swap status words). Data-phase commands (`KERN_WRITE`, bulk write, `SET*REGS`, set-FS/GS-base) send two status words, while info/version commands reply directly without a leading status word.

| Namespace | Count | Representative Commands |
| :--- | :---: | :--- |
| **Info / Ping** | 5 | `VERSION`, `FW_VERSION`, `BRANDING`, `PLATFORM_ID`, `NOP` |
| **Process** | 34 | `READ`, `WRITE`, bulk write (`0xBDAACC04`), `MAPS`, `CALL`, `SCAN_*`, Turbo `*`, `DISASM_*`, assemble (`0xBDAA0024`) |
| **Debug** | 20 | `ATTACH`, `SET_BREAKPOINT`, `GETREGS`, FS/GS base (`0xBDBB000E`/`0F`), `STEP`, `CONTINUE` |
| **Kernel R/W** | 3 | `KERN_BASE`, `KERN_READ`, `KERN_WRITE` |
| **Console** | 6 | `NOTIFY`, `PRINT`, `REBOOT`, `INFO`, `END`, foreground app (`0xBDDD0006`) |
| **Total** | **68** | Canonical spec covering all 68 commands & kernel syscalls in **[PROTOCOL.md](PROTOCOL.md)** (excludes 3 dev-only diagnostics stripped from release builds) |

<details>
<summary><strong>Minimal Python Client Example (<code>CMD_VERSION</code>)</strong></summary>

```python
import socket, struct

PACKET_MAGIC = 0xFFAABBCC
CMD_VERSION  = 0xBD000001

s = socket.create_connection(("<PS4_IP>", 744))
s.sendall(struct.pack("<III", PACKET_MAGIC, CMD_VERSION, 0))
(length,) = struct.unpack("<I", s.recv(4))
print("server version:", s.recv(length).decode())
```

</details>

---

## Building from Source

Prerequisites: a Linux host (native or WSL2) with `gcc`, `ar`, `objcopy`, `elfedit`, and `strip`. No cross-compiler is required - the payload compiles with host `gcc` using freestanding AMD Jaguar flags (`-march=btver2 -m64 -mabi=sysv -mcmodel=small -nostdlib -nostartfiles`), `-O3 -DNDEBUG` for Zydis, `-O2` for the rest, and link-time dead-code stripping (`-ffunction-sections -fdata-sections -Wl,--gc-sections`).

```bash
(cd debugger && make clean)
(cd kdebugger && make clean)
(cd installer && make clean)
./build.sh
```

Output: **`ps4debug-ng.bin`** at the repository root.

<details>
<summary><strong>Source Layout &amp; Vendored Dependencies</strong></summary>

### Source Layout

```text
.
├── build.sh                 # one-command full build
├── ps4debug-ng.bin          # deployable payload sent to the PS4
├── debugger/                # userland TCP server
│   ├── source/              # server, proc, debug, kern, net, console handlers
│   ├── include/             # protocol.h, debug.h, kern.h, ...
│   ├── third_party/zydis/   # Zydis amalgamation (decoder-only)
│   └── PROTOCOL.md          # pointer to root PROTOCOL.md (canonical spec)
├── kdebugger/               # kernel module (installs sys_proc_* / sys_kern_*)
│   └── source/              # elf, hooks, proc, main
├── installer/               # self-extracting payload loader
│   └── source/              # elf loader, installer entry
├── ps4-payload-sdk/         # libPS4 - freestanding userland runtime
└── ps4-ksdk/                # libKSDK - kernel-side helpers
```

### Vendored Dependencies

Everything required to build is checked into the repository (zero network fetches during build):

- **Keystone** (0.9.2-based fork) - on-console x86-64 assembler (`0xBDAA0024`), x86-only (`-fno-exceptions -fno-rtti`, static).
- **Zydis** amalgamation - decoder-only disassembler (`ZYAN_NO_LIBC`, `-DNDEBUG`).
- **libc++ / libc++abi / libunwind** (`debugger/third_party/cxxrt`) - C++ runtime linked by Keystone.
- **libPS4** (`ps4-payload-sdk`) & **libKSDK** (`ps4-ksdk`) - freestanding userland and kernel helpers.

</details>

---

## Credits

| Contributor / Project | Contribution |
| :--- | :--- |
| **Pharaoh2k** | Maintainer and author of ps4debug-NG releases |
| **OSR** (OpenSourcereR) | Author of the clean-room rewrite (Zydis disassembly, iterative scan pipeline, auth gating, side-channel interrupts, multi-FW patch table) |
| **jogolden** | Original public `ps4debug` and wire-protocol foundation |
| **Ctn & SiSTRo** | Authors of `ps4debug v1.1.19` (compatibility baseline) |
| **DeathRGH** | Frame4 author and inspiration |
| **Zydis & Keystone** | Unmodified MIT-licensed x86-64 disassembler and LLVM-MC assembler |

---

## License

Licensed under the **GNU General Public License v3.0** - see [LICENSE.txt](LICENSE.txt) for full terms. You may use, study, modify, and redistribute this software freely; if you distribute a modified binary, you must make the complete corresponding source code available under GPL-3.0. Provided without warranty of any kind.

For the original upstream work this project is based on, see golden's public `ps4debug` repository. Any redistribution of this fork must preserve attribution to the original author.
