# How the exploit works

This document explains `glv8` (`configfs-mm-reclaim-v1`) as implemented in
`src/gl_root.c` and `src/gl_reclaim.h`. Function names in backticks refer to the
real code so you can follow along.

> **Scope.** Everything here is a property of the specific kernel build
> `4.19.195-ab200715` on this TV. Addresses and offsets come from the shipped
> `vmlinux`/`kallsyms` and from live `/proc` reads; they are not generic.

---

## 0. The bug in one paragraph

`FUTEX_CMP_REQUEUE_PI` makes one task wait on a PI futex owned by another. The
kernel builds an `rt_mutex_waiter` on the waiter's kernel stack and links it
into the owner's `rt_mutex` wait list, which is an `rb_node` tree
(`rt_mutex_waiter.tree_entry`). A race in the requeue path can leave a waiter
node in the tree after the waiter has been woken and its stack frame reused /
freed - a use-after-free of the waiter. Because the reclaim primitives on this
kernel put attacker bytes in a predictable freed page, the exploit arranges for
that freed waiter memory to contain a *forged* `rt_mutex_waiter` whose
`tree_entry` is a forged `rb_node`. When the kernel later balances/erases the
tree, `rb_erase` performs a store derived from that node - a controlled kernel
write. CVE-2026-43499 is this futex PI requeue UAF.

`glv8` does not need the freed waiter to land in one exact object. It:
1. makes a whole **page** of attacker data reclaimable,
2. places a forged waiter + owner task + fake `file_operations` in that page,
3. lets the UAF link/erase operate on the forged structures, and
4. detects the resulting write in its own page.

---

## 1. Stage 1 - profile (addresses and offsets)

`gl_profile.c` parses `profiles/ph0m_200715.conf`. It must match the running
device (`ro.product.device`, fingerprint, `uname.release`) and supplies:

| Field | Example (this TV) | Meaning |
|---|---|---|
| `address.init_task` | `0xc11299c0` | `init_task` (task list head) |
| `address.ashmem_misc_fops` | `0xc11a6338` | `ashmem_misc.fops` field to overwrite |
| `address.ashmem_fops` | `0xc0ca2988` | real ashmem `file_operations` |
| `address.configfs_read_file` | `0xc03a8b3c` | used as fake `.read` (KRW read) |
| `address.configfs_write_file` | `0xc03a897c` | used as fake `.write` (KRW write) |
| `address.selinux_enforcing` | `0xc123725c` | address of `struct selinux_state` |
| `offset.task_tasks` | `0x300` | `task_struct.tasks` list node |
| `offset.task_real_cred`/`task_cred` | `0x4b4`/`0x4b8` | credential pointers |
| `offset.task_comm` | `0x4bc` | process name |
| `offset.fops_*` | 0x08/0x24/0x2c/0x34/0x3c | read/ioctl/mmap/open/release |
| `offset.configfs_*` | 0x10/0x18/0x2c | fake configfs buffer fields |

`validate_loaded_profile()` rejects a profile whose `exploit.path` is not
`configfs-mm-reclaim-v1` or whose addresses are implausible. See
[`DEVICE_PROFILE.md`](DEVICE_PROFILE.md) for how the numbers were derived.

---

## 2. Stage 2 - leak a reclaimable `mm_struct` slab page

The kernel's `mm_struct` cache is the reclaim target because `fork()` allocates
one and `exit()` frees it in bulk, giving the exploit many controllable frees.

`prepare_reclaimed_page()` (in `gl_reclaim.h`):

1. **Shape the cache.** Allocate `32 * MM_OBJS` held `mm_struct`s
   (`alloc_held_mm()`), then `(1 + MM_PARTIALS) * MM_OBJS` more. With the
   measured geometry `MM_OBJS = 8`, `MM_SLAB_SIZE = 4096`, this fills and
   drains the per-CPU partial lists so later frees reach the buddy allocator.
2. **Leak an `mm` address.** A child runs `ks_find_collisions_child()`: it
   measures futex hash-bucket collision timings to recover the child's
   `mm_struct` pointer (`ks_solve_mm()`). The child's `/proc/<pid>/mem` is held
   open so the mm cannot be freed yet.
3. **Free the target slab.** `MM_OBJS` more held mms are allocated, then the
   leak child is killed and its fd closed. The page that held the target
   `mm_struct` is now free.
4. **Record geometry.** `g_leak_mm_val`, `g_leak_page_base_val`,
   `g_leak_index_val` are stashed and later netlogged as
   `leak mm=... slab_page=... slot=... index=...`.
   `page_base = leaked_mm & ~(MM_SLAB_SIZE - 1)`, so the payload base must
   equal the page base; payload byte 0 is `page_base`.

**Why order-0 matters.** On this kernel `/proc/slabinfo` reports
`mm_struct 512 8 1`: 8 objects of 512 B in **one 4 KB page (order-0)**. The
original code modelled 16 objects in an 8 KB order-1 slab. With the wrong
model, `page_base` was an 8 KB-aligned guess and the payload had to occupy two
adjacent order-0 slabs that the buddy allocator must coalesce - a rare event.
With `MM_OBJS=8`, `MM_SLAB_SIZE=4096`, `RECLAIM_DATA=3840`, the target page and
the spray object are the same single page. That is the hit-rate fix.

---

## 3. Stage 3 - groom and spray

`launch_socket_reclaim()` / `setup_socket_reclaim()`:

- Create `g_reclaim_pages` (default 1024, used as 2048 in the grinders) AF_UNIX
  `SOCK_STREAM` socket pairs.
- Build the payload once (`fill_reclaim_payload()`) based on `page_base`, then
  `send()` it on every socket. `RECLAIM_DATA = 3840` is measured to be the
  largest `send()` that still lands in `kmalloc-4k` (1 object per page, object
  == page base). 3968 B and above fall out of the slab caches into the page
  allocator; 8192 B consumes an order-1 buddy block, i.e. needs coalescing.
- Free order matters. The measured-good order is
  `close(pre)` -> `close(leak_fd)` -> `close(post/spray/prep)` -> yield x16 -> spray.
  Freeing the leak child's mm last was tried and **failed 0/40** (the page
  parks on the CPU partial list and never reaches buddy), so do not reorder it.

The payload (`fill_reclaim_payload`) lays out, inside the page:

| Offset | Structure |
|---|---|
| `0x100` | fake `rt_mutex` (wait list pointing at `0x140`, owner = fake task or NULL) |
| `0x140` | fake `rt_mutex_waiter` (`task` = `PI_TASK`, `lock` = fake lock) |
| `0x200` | fake `file_operations` (`.read`=configfs_read_file, `.write`=configfs_write_file, `.ioctl`/`.mmap`/`.open`/`.release` = real ashmem handlers) |
| `0x400` | fake `task_struct` (priorities, `pi_lock`, `pi_blocked_on`, ...) |
| `0x00` | rb_node values used by the erase write (`a`, `b`) |

`GL_OWNER_NULL` replaces the fake owner pointer with NULL so
`rt_mutex_adjust_prio_chain` returns right after the dequeue/enqueue - the
`rb_erase` marker still fires, but the kernel never walks the fake owner task.

---

## 4. Stage 4 - trigger and the write

`main()` creates three cooperating threads (`waiter_fn`, `owner_fn`,
`consumer_fn`) pinned to `exploit.waiter_core` / `consumer_core`, then calls:

```c
syscall(__NR_futex, &f_wait, FUTEX_CMP_REQUEUE_PI, 1, (void *)1, &f_pi_target, 0);
```

The expected return is `errno = 35` (EAGAIN), which means the requeue raced as
intended. The consumer thread fires `set_nice()` shortly after
(`CONSUMER_DELAY_US`, 45 ms in the tuned runs) to widen the window.

During the race the kernel operates on the forged structures in our reclaimed
page. `make_reclaimed_write_payload(target)` sets the two words at `0x00`/`0x04`:

```c
put_a32(0x00, g_write_value ? g_write_value : g_fake_fops);  /* a */
put_a32(0x04, target);                                        /* b */
```

The erase stores `target` into our payload at `GL_FOPS_ERASE_MARKER_OFF`, which
is what the scan looks for. `target` is normally `ASHMEM_MISC_FOPS`; the
selftest moves it to `g_fake_fops + 0x300` inside our own page.

---

## 5. Stage 5 - verify the write

After the trigger the exploit scans its own sockets with `MSG_PEEK`
(`find_fake_fops_word_fast`) for the marker value at the known offset. A hit
means the kernel wrote into our page and the primitive is live:

```
m scan done hit=182 passes=1 ms=1     <- hit
m scan done hit=-1 passes=125 ms=3036 <- miss
```

On a miss the fake `fops` was never installed, so the process exits cleanly and
the next attempt can run without a reboot. On a hit `g_hit_ok = 1` and the
process must stay alive (it holds the reclaim page); `GL_NO_RETRY_EXEC` turns
that into an intentional `pause()` instead of `execv`.

---

## 6. Stage 6 - fake `fops` -> arbitrary read/write

The marker write is aimed at `ashmem_misc.fops` (the `fops` pointer of the
`miscdevice` for `/dev/ashmem`), repointing it at `g_fake_fops` (offset `0x200`
in our page). Our fake table copies the real ashmem `ioctl`/`mmap`/`open`/
`release` so the device keeps working, but sets:

- `.read  = configfs_read_file`
- `.write = configfs_write_file`

`configfs_read_file`/`configfs_write_file` operate on
`file->private_data` as a `struct configfs_buffer` and use its `page` pointer
(`offset.configfs_page = 0x10`), `mutex` (`0x18`) and `needs_read_fill`
(`0x2c`). `set_ashmem_blob()` (via `ASHMEM_SET_NAME`) overwrites that buffer
inside our page, so we can point `page` at any kernel address and then:

- `kernel_read_once(fd, target, buf, len)` -> set `page = target`, `pread()` up
  to 255 bytes at a time (using `pread` so `f_pos` does not advance).
- `kernel_write_once(fd, target, data, len)` -> set `page = target - 1`, then
  `write()` `len + 1` bytes from a deliberately faulting user buffer. The
  configfs fault path does `memset(page, 0, count)`, so it **zeroes**
  `target - 1 ... target + len - 1`.

### The off-by-one that matters

Both helpers are shifted by one byte on this build:

- `kernel_read_once(fd, X, buf, 4)` returns the bytes at `X - 1 ... X + 2`.
- `kernel_write_once(fd, T, len)` zeroes `T - 1 ... T + len - 1`.

The code compensates. This is exactly why the SELinux write below uses
`target = selinux_state + 1, len = 1`.

---

## 7. Stage 7 - root credentials

`find_current_task(fd)` reads `init_task.tasks.next`, walks the circular task
list (one 512-byte `kernel_read_once` snapshot per task covers
`tasks`, `cred`, `real_cred`, `comm`), and matches `comm` against our own name
from `prctl(PR_GET_NAME)`.

`patch_current_credentials(fd, task)` then:
1. reads `real_cred` and `cred`,
2. `kernel_zero_credential_ids()` zeroes the UID/GID fields (9 consecutive
   words starting at `cred + 4`),
3. `kernel_clear_securebits()`,
4. `kernel_grant_full_caps()` sets `cap_permitted`/`cap_effective`/`cap_bset`
   to all-ones,
5. re-reads and verifies the IDs are all zero.

After this the calling thread is `uid=0` with full capabilities.

---

## 8. Stage 8 - disable SELinux without rebooting

`kernel_set_permissive(fd, task)` must flip `selinux_state.enforcing` to 0 while
leaving the rest of the struct valid.

On this kernel `CONFIG_SECURITY_SELINUX_DISABLE` is unset and
`CONFIG_SECURITY_SELINUX_DEVELOP=y`, so the struct layout is:

| Offset | Field | Required |
|---|---|---|
| `+0` | `enforcing` | **must become 0** |
| `+1` | `checkreqprot` | already 0; safe to rewrite |
| `+2` | `initialized` | **must stay 1** |

Clearing `initialized` breaks every SID->context lookup (EINVAL): binder
transactions fail, `org.droidtv...`/`zygote` crash, and init's zygote restart does
`write /sys/power/state on` -> **the TV reboots**. That was the original
post-root reset. (The symbol named `selinux_enforcing` in the profile is
actually the address of `struct selinux_state`, not a standalone bool.)

Because `kernel_write_once(T, len)` zeroes `T-1 ... T+len-1`:
- `T = +0, len = 1` would also zero `+(-1)`, the top byte of the adjacent
  `avc_callbacks`;
- `T = +1, len = 2` zeroes `+0,+1,+2` and kills `initialized`;
- **correct: `T = +1, len = 1`** -> zeroes `+0` and `+1` only.

The function also:
- reads `/sys/fs/selinux/status` (the userspace status page) and locates the
  matching kernel virtual address by scanning nearby pages for the same
  version/`enforcing`/`policy`/`deny`/`seq` values,
- logs `[perm] ... raw=...`, writes the byte, and re-reads it,
- hard-proves the result by opening a block device as `uid=0` in the shell
  domain - that only succeeds once SELinux actually stops enforcing.

`getenforce` should now print `Permissive` and `--client id` should print
`uid=0(root)`.

---

## 9. Stage 9 - serve root

`prepare_root_listener()` binds an abstract Unix socket named
`@ghostlock_root`. `root_client()` implements `--client COMMAND...`: it connects,
sends the command line, and streams the output back. `su_main()` provides a
`su`-compatible entry point. Optional bind shells (`BIND_SHELL_PORT`,
`LM_SHELL_PORT`) and `mount_su_all()` can be enabled for interactive use.

This daemon is what `gl_grind4.ps1` and `gl_measure.ps1` use, so commands run as
real root without needing `su` on the device.

---

## 10. Stability engineering (why the box survives)

- **Post-hit logging is over TCP.** Once `ashmem_misc.fops` is hijacked, file
  I/O (diag writes, stderr to the run log) can stall in writeback/direct
  reclaim and trip the watchdog. `netlog()` sends short lines over a
  non-blocking socket to the host; `hot_silence_stdio()` redirects stdio to a
  pre-opened `/dev/null`.
- **No page allocations after the hit.** The marker scan uses a static
  `g_peekbuf`, not a fresh 8 KB allocation.
- **The reclaim page must stay mapped.** `GL_NO_RETRY_EXEC` holds the process
  (`pause()`) instead of re-execing, because `execv`/`_exit` would close the
  CLOEXEC reclaim sockets and free the page the kernel's `fops` now points at.
- **Never `pkill` a live instance.** Wait for `pidof` to be empty; retries are
  host-side relaunches.
- **Memory pressure matters.** The kernel runs close to OOM; the grinders call
  `am kill-all` / `pm trim-caches` before a run so reclaim/vmscan does not
  perturb the slab geometry.

---

## 11. Tuning and measurement knobs

All are environment variables read by `main()`/`apply_tuning()`:

| Variable | Effect |
|---|---|
| `GL_FAST` | minimal post-hit work |
| `GL_HOT_OPEN` | consumer opens/probes ashmem in the trigger slice |
| `GL_HOT_NOOP` | consumer makes no post-hit fd syscalls; classify by scan |
| `GL_NO_RETRY_EXEC` | on a hit, `pause()` instead of re-exec |
| `GL_NO_SYNC` | keep diag in page cache until root |
| `GL_CONSUMER_DELAY_US` | delay between trigger and `set_nice` |
| `GL_PRE_OBJS` / `GL_RECLAIM_PAGES` | grooming / spray depth |
| `GL_MAIN_CORE`/`GL_OWNER_CORE`/`GL_HB_CORE` | CPU pinning |
| `GL_NETLOG` | `host:port` for the TCP telemetry sink |
| `GL_SELFTEST_WRITE` | move the write target inside our own page (measurement) |
| `GL_DIRECT_WRITE` | return right after the scan (measurement) |
| `GL_OWNER_NULL` | NULL the fake owner in the forged waiter |
| `GL_KRW_TRACE` / `GL_SS_TRACE` | verbose KRW / stamp tracing over netlog |

`GL_SELFTEST_WRITE` + `GL_DIRECT_WRITE` is the harmless measurement mode; see
[`MEASUREMENT.md`](MEASUREMENT.md).
