# Reference material

These files are **study material**, not linked into the exploit. They document
the kernel behaviour and the exact build that the device profile targets.

| File | What it is | License |
|---|---|---|
| `kconfig_200715.txt` | Kernel config for `4.19.195-ab200715` (confirms `CONFIG_SECURITY_SELINUX_DEVELOP=y`, `CONFIG_SECURITY_SELINUX_DISABLE` unset, etc.) | GPL-2.0 (kernel config) |
| `futex_4.19.c` | Linux 4.19 `kernel/futex.c`, used to study the PI requeue path | GPL-2.0 |
| `rtmutex_4.19.c` | Linux 4.19 `kernel/locking/rtmutex.c`, used to study the waiter/rbtree handling | GPL-2.0 |
| `do_futex_200715.asm` | Disassembly of the target's `do_futex` | derived from GPL-2.0 kernel |
| `rb_erase_cached_200715.asm` | Disassembly of `rb_erase_cached` (the write primitive) | derived from GPL-2.0 kernel |
| `configfs_read_file.asm` | Disassembly of the fake `.read` handler | derived from GPL-2.0 kernel |
| `configfs_write_file.asm` | Disassembly of the fake `.write` handler | derived from GPL-2.0 kernel |

The kernel sources are included only to make the offset derivation auditable.
If you redistribute this repository, keep the GPL-2.0 notices for these files;
they are separate works from the exploit source in `../src`.
