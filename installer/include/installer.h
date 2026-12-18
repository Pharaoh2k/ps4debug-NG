// SPDX-License-Identifier: GPL-3.0-only

#ifndef _INSTALLER_H
#define _INSTALLER_H

#include <ksdk.h>
#include "proc.h"

#define PAYLOAD_BASE 0x926600000
#define PAYLOAD_SIZE 0x400000

/* Distinct runinstaller() results. They come back in rax from
 * syscall(11, runinstaller), so a loader can tell where an install stopped. */
#define PS4DBG_RC_KSDK          0x11  /* init_ksdk: unknown firmware or guard mismatch */
#define PS4DBG_RC_MISMATCH      0x12  /* patch_kernel: a site is in an unknown form */
#define PS4DBG_RC_SLOTS         0x13  /* syscalls 257-262 partly taken by someone else */
#define PS4DBG_RC_KDBG          0x14  /* load_kdebugger failed */
#define PS4DBG_RC_DEBUGGER      0x15  /* load_debugger (SceShellCore injection) failed */
#define PS4DBG_RC_KDBG_PRESENT  0x16  /* internal: kdebugger was already installed */

int runinstaller();

#endif
