# Device profile

The exploit is address-dependent. This document describes the profile for the
Philips 70PUS7906/12 and how to rebuild it for a different firmware.

---

## Target identification

| Property | Value |
|---|---|
| Board | `PH0M_EA_T32` |
| SoC | `m7332` (MStar / MediaTek), 4x Cortex-A53 |
| Kernel | `4.19.195-ab200715` (`armv7l`) |
| Android | 11, `RTM2.210929.098/200715` |
| eMMC | `mmcblk0`, 7,634,944 blocks, 38 `by-name` partitions |

A profile is only valid if `match.ro.product.device`,
`match.ro.build.fingerprint`, `match.ro.build.version.incremental`,
`match.uname.release` and `match.uname.machine` all equal the live device.
`gl_profile_select_embedded()` will otherwise refuse the profile.

---

## Where the numbers come from

The profile header states it plainly:

```ini
# Derived offline from 4.19.195-ab1432 vmlinux; device kernel is 4.19.195-ab200715.
# All SHA-256 anchors are format-valid; only the kernel hash is a real measurement.
```

The workflow used:

1. **Obtain a reference kernel image** (`vmlinux`/`Image`) from the firmware
   and identify it (`file`, ARM `Image` header, `4.19.195`).
2. **Symbol lookup** with `nm`/`objdump -t` (`reference/` contains the
   disassembly slices used). Key symbols:
   - `init_task`, `ashmem_misc`, `ashmem_fops`, `ashmem_open`,
     `ashmem_release`, `ashmem_ioctl`, `ashmem_mmap`,
   - `configfs_read_file`, `configfs_write_file`,
   - `selinux_state` (referenced in the profile as `selinux_enforcing`).
3. **Struct offsets** by disassembling the functions that touch them
   (`do_futex`, `rt_mutex_*`, `configfs_*_file`, task/cred accessors) and by
   reading neighbouring fields. `reference/kconfig_200715.txt` confirms the
   relevant config options (e.g. `CONFIG_SECURITY_SELINUX_DISABLE` unset,
   `CONFIG_SECURITY_SELINUX_DEVELOP=y`).
4. **Live confirmation** on the device:
   - `/proc/kallsyms` is readable by `shell` but addresses are zeroed while
     `kptr_restrict` is set; the exploit's `GL_KALLSYMS=1` child writes `0` to
     `/proc/sys/kernel/kptr_restrict` first, so a later capture has real
     addresses.
   - `post-root` snapshots (`GL_SNAP=1`) of `init_task` and `ashmem_misc`
     confirm the layout against the running kernel.

`analysis.kernel_sha256` in the profile is a real measurement of the live
kernel image; the other `analysis.*` hashes are format-valid placeholders.

---

## Addresses

| Key | Value | Notes |
|---|---|---|
| `address.init_task` | `0xc11299c0` | task list head |
| `address.pi_task` | `0xc11299c0` | fake owner task used in the forged waiter |
| `address.ashmem_fops` | `0xc0ca2988` | real ashmem `file_operations` |
| `address.ashmem_misc_fops` | `0xc11a6338` | `ashmem_misc.fops` - the write target |
| `address.ashmem_open/release/ioctl/mmap` | `c085ca7c` / `c085bad0` / `c085c37c` / `c085bb60` | copied into the fake fops |
| `address.configfs_read_file` | `0xc03a8b3c` | fake `.read` (KRW read) |
| `address.configfs_write_file` | `0xc03a897c` | fake `.write` (KRW write) |
| `address.selinux_status_page` | `0xc123725c` | address of `struct selinux_state` |
| `address.mem_map` | `0xc122dc54` | `mem_map` (page array) |
| `address.pfn_offset` | `0xc0008000` | lowmem mapping base |

`layout.page_struct_size = 36`, `layout.lowmem_va_sub = 0x80000000` describe the
ARM32 `struct page` and the direct-map offset.

---

## `task_struct` and `cred` offsets

| Key | Value |
|---|---|
| `offset.task_tasks` | `0x300` |
| `offset.task_real_cred` | `0x4b4` |
| `offset.task_cred` | `0x4b8` |
| `offset.task_comm` | `0x4bc` |
| `offset.cred_cap_permitted` | `0x30` |
| `offset.cred_cap_effective` | `0x38` |
| `offset.cred_cap_bset` | `0x40` |

`find_current_task()` reads `init_task + task_tasks + 4` and walks the list one
512-byte snapshot at a time; a single snapshot covers `tasks.next/prev` (`0x300`),
`real_cred`/`cred` (`0x4b4`/`0x4b8`) and `comm` (`0x4bc`).

---

## PI / rtmutex offsets (forged waiter)

| Key | Value |
|---|---|
| `offset.task_prio` | `0x34` |
| `offset.task_static_prio` | `0x38` |
| `offset.task_normal_prio` | `0x3c` |
| `offset.task_rt_priority` | `0x40` |
| `offset.task_sched_class` | `0x44` |
| `offset.task_pi_lock` | `0x54c` |
| `offset.task_pi_waiters` | `0x554` |
| `offset.task_pi_top_task` | `0x55c` |
| `offset.task_pi_blocked_on` | `0x560` |

`stamp.waiter_depth = 0x210` and `stamp.copy_depth = 0x220` record the observed
stack depths of the waiter and copy paths used to place the forged waiter; the
exploit verifies them at runtime (`[stamp] ... delta=-16`).

---

## `file_operations` and `configfs_buffer`

| Key | Value |
|---|---|
| `offset.fops_read` | `0x08` |
| `offset.fops_ioctl` | `0x24` |
| `offset.fops_mmap` | `0x2c` |
| `offset.fops_open` | `0x34` |
| `offset.fops_release` | `0x3c` |
| `offset.configfs_page` | `0x10` |
| `offset.configfs_mutex` | `0x18` |
| `offset.configfs_needs_read_fill` | `0x2c` |

The fake fops copies the real ashmem `ioctl`/`mmap`/`open`/`release` so
`/dev/ashmem` keeps working, but sets `.read`/`.write` to the configfs handlers.
Those handlers treat `file->private_data` as a `struct configfs_buffer`; the
`page` pointer at `0x10` is what gives arbitrary kernel read/write.

---

## SELinux layout (the reboot fix)

`address.selinux_enforcing` is the address of **`struct selinux_state`**, not a
standalone bool. With `CONFIG_SECURITY_SELINUX_DISABLE` unset and
`CONFIG_SECURITY_SELINUX_DEVELOP=y`:

| Offset | Field | Must be |
|---|---|---|
| `+0` | `enforcing` | 0 after the write |
| `+1` | `checkreqprot` | already 0 |
| `+2` | `initialized` | **stays 1** |

The kernel primitives are shifted by one byte:

- `kernel_read_once(fd, X, buf, 4)` returns `X-1 ... X+2`;
- `kernel_write_once(fd, T, len)` zeroes `T-1 ... T+len-1`.

Therefore the safe call is `T = selinux_state + 1, len = 1`, which zeroes
`+0` and `+1` only. Clearing `+2` (`initialized`) breaks every SID->context
lookup, crashes zygote, and reboots the TV - this was the original post-root
reset.

The exploit also refuses to write unless the live bytes look like
`[.., enforcing=1, checkreqprot=0, initialized=1]`, and it hard-proves the
result by opening a block device as root in the shell domain.

---

## Rebuilding for another firmware

1. Extract the firmware's `vmlinux`/`Image`; confirm the kernel release.
2. Recover the symbols (the build may ship a `System.map`, or you can use
   `kallsyms` after temporarily lifting `kptr_restrict` as root on a device you
   control).
3. Disassemble `do_futex`/`rt_mutex_*`, `configfs_read_file`/`write_file`,
   `ashmem_*` and task/cred accessors to recover the offsets above.
4. Fill in a new `profiles/<device>.conf` with the correct `match.*` values and
   the `analysis.kernel_sha256` of the real image.
5. Validate with `./glv8 --check-profile -d <profile-dir>` (or the
   `--profile` flag) before triggering anything.

Never copy these addresses to a different firmware: a wrong `init_task` or
`selinux_state` can panic the kernel immediately.
