# GhostLock (`glv8`) - local root on the Philips 70PUS7906/12 (CVE-2026-43499)

`glv8` is a self-contained Linux/ARM local-privilege-escalation exploit for the
Philips 70PUS7906/12 Android TV (board `PH0M_EA_T32`, SoC `m7332`, 4x Cortex-A53,
kernel `4.19.195-ab200715`, Android 11 `RTM2.210929.098/200715`). It is the
`configfs-mm-reclaim-v1` exploitation path for **CVE-2026-43499** ("GhostLock"),
a use-after-free in the futex priority-inheritance requeue path.

Starting from an unprivileged `shell` (adb) process it reaches `uid=0`, clears
SELinux enforcing **without rebooting the TV**, and exposes a root command
interface over an abstract Unix socket (`@ghostlock_root`).

> **Authorized hardware only.** This code modifies kernel memory and SELinux
> state. Run it only on devices you own or are explicitly authorized to test.
> There is no warranty; a mistake can brick the TV or corrupt its eMMC. Read
> [`docs/ETHICS_AND_LEGAL.md`](docs/ETHICS_AND_LEGAL.md) before running anything.

> **Scope & portability**
>
> - **One exact build is proven:** Philips 70PUS7906/12 (`PH0M_EA_T32`), kernel
>   `4.19.195-ab200715`, Android 11, `armv7l`. The profile is firmware-locked;
>   [`docs/REPRODUCE.md`](docs/REPRODUCE.md) is the end-to-end path.
> - **Not a drop-in for other TVs.** This is one working target plus a method.
>   Porting means deriving a new profile (addresses + struct offsets) from that
>   device's `vmlinux` (see [`docs/DEVICE_PROFILE.md`](docs/DEVICE_PROFILE.md)),
>   and the device must still have an unpatched CVE-2026-43499 in 4.19 futex PI,
>   `/dev/ashmem`, configfs, SELinux `DEVELOP=y`, no KASLR /
>   `RANDOMIZE_KSTACK_OFFSET`, and a 32-bit `armv7l` userspace. Newer arm64 /
>   Android 12+ / GKI kernels need the work redone, not just a new profile.

---

## What is proven on real hardware

These are measured results on the target TV, not projections:

| Result | Evidence |
|---|---|
| **Root + SELinux permissive, no reboot** | `getenforce` = `Permissive`, `--client id` = `uid=0`, same `boot_id` before/after, survived > 35 min post-root |
| **Hit-rate improvement (real path)** | order-0 geometry: 6 roots in 7 attempts; old order-1 geometry baseline: 2 hits in 34 attempts (~5.9 %) |
| **Clean per-attempt measurement** | harmless selftest mode, same boot: order-0 **8/8 hits**, old order-1 **0/4 hits** |

The order-0 geometry change matches the kernel's *actual* `mm_struct` slab
(8 x 512 B objects in one 4 KB page), instead of the 16-object / 8 KB slab the
original code assumed. See [`docs/MEASUREMENT.md`](docs/MEASUREMENT.md).

---

## The chain in one minute

1. **Profile** - load kernel addresses and struct offsets for this exact build
   (`init_task`, `ashmem_misc`, `ashmem_fops`, `configfs_read_file/write_file`,
   `selinux_state`, `task_struct`/`cred`/`fops` offsets).
2. **Leak a reclaimable slab page** - fork worker children, solve the target
   `mm_struct` address through a futex-hash timing side channel, and learn the
   slab page base and object index.
3. **Groom the `mm_struct` cache** - hold objects, free the target slab pages,
   then spray AF_UNIX `SOCK_STREAM` sockets whose `send()` payload lands in the
   freed page (3840 B -> `kmalloc-4k`, one object per page).
4. **Trigger the UAF** - `FUTEX_CMP_REQUEUE_PI` with a forged
   `rt_mutex_waiter`/`task_struct` inside the reclaimed page. The kernel's
   `rb_erase` writes a controlled word into our payload (the "landmine" marker).
5. **Verify the write** - scan our own sockets for the marker; `hit >= 0` means
   the primitive is live.
6. **Turn the write into read/write** - repoint `ashmem_misc.fops` at a fake
   `file_operations` in our page whose `.read`/`.write` are
   `configfs_read_file`/`configfs_write_file`. Controlled `ASHMEM_SET_NAME`
   blobs then give arbitrary kernel read/write (KRW).
7. **Become root** - walk `init_task.tasks`, find our task by `comm`, zero the
   `cred` UID/GID fields and securebits, grant full capabilities.
8. **Disable SELinux safely** - zero only `selinux_state+0` (`enforcing`) and
   `+1` (`checkreqprot`) with a one-byte write, leaving `+2` (`initialized`) = 1.
9. **Serve root** - start the `@ghostlock_root` daemon and `--client` interface
   used for shell access.

Full technical detail: [`docs/HOW_IT_WORKS.md`](docs/HOW_IT_WORKS.md).

---

## Repository layout

```
src/                 exploit source (build these three .c files)
  gl_root.c          trigger, KRW, credential patch, SELinux, root daemon
  gl_profile.c/.h    runtime profile parser/matcher
  gl_reclaim.h       mm_struct leak, grooming, AF_UNIX skb reclaim
  gl_profiles_embedded.h  built-in profiles
  gl_prop_shim.c     small property-access shim
profiles/
  ph0m_200715.conf       runtime profile for PH0M_EA_T32 / 4.19.195-ab200715
host/                Windows PowerShell host tooling
  gl_netlog.ps1          TCP telemetry sink (post-hit safe log channel)
  gl_grind4.ps1          launch/retry/reboot grinder (real exploit)
  gl_measure.ps1         harmless selftest hit-rate measurement
  gl_ab2.ps1             interleaved per-attempt A/B measurement
  analyze_geom*.ps1      reclaim-index vs hit analysis
device/              on-device probe sources
  slabprobe.c, slabprobe2.c, slab.sh   allocator-geometry measurement
reference/           kernel material used to derive/verify the profile
  kconfig_200715.txt, futex_4.19.c, rtmutex_4.19.c, key disassembly
docs/                HOW_IT_WORKS, REPRODUCE, MEASUREMENT, DEVICE_PROFILE,
                     TROUBLESHOOTING, ETHICS_AND_LEGAL
```

---

## Quick start (Windows host, ARM cross toolchain)

> The host scripts are PowerShell and assume adb at a path you set once. See
> [`docs/REPRODUCE.md`](docs/REPRODUCE.md) for the full, copy-pasteable flow.

```powershell
# 1. Build the default (order-1) or the order-0 high-hit-rate variant
.\host\build.ps1                 # -> build/glv8            (default)
.\host\build.ps1 -Order0         # -> build/glv8_order0     (8/8 selftest hits)

# 2. Push and run one attempt (one trigger per launch)
adb push build\glv8_order0 /data/local/tmp/gl/glv8
adb shell "chmod 755 /data/local/tmp/gl/glv8"
adb shell "cd /data/local/tmp/gl && ./glv8 --profile profiles/ph0m_200715.conf --tries 1"

# 3. Verify
adb shell getenforce                       # -> Permissive
adb shell "/data/local/tmp/gl/glv8 --client id"   # -> uid=0(root)
```

If the first attempt misses, relaunch (the exploit exits cleanly); if a hit
succeeds, **do not kill the process** - it holds the reclaimed page that keeps
the fake `fops` alive.

---

## Measuring the hit rate

`gl_measure.ps1` runs the exploit in a harmless "selftest" mode
(`GL_SELFTEST_WRITE=1 GL_DIRECT_WRITE=1`): the write target is moved inside our
own reclaimed page and the process exits right after the marker scan, so a hit
does **not** hijack `ashmem_misc.fops` and the TV stays clean. Use the **full
real-path environment**; a stripped environment can hang the trigger and reboot
the box (see `docs/MEASUREMENT.md`).

```powershell
.\host\gl_measure.ps1 -Attempts 40 -Binary glv8_order0 -ExtraEnv $env:GL_FULL
```

---

## Credits and provenance

- Vulnerability path and exploitation concept: **GhostLock**, CVE-2026-43499.
- This implementation, device profile, allocator measurements, and host
  tooling were produced during authorized testing on one owned
  Philips 70PUS7906/12.
- `reference/futex_4.19.c` and `reference/rtmutex_4.19.c` are Linux kernel
  sources (GPL-2.0) used only for study; they are **not** linked into the
  exploit. See [`reference/README.md`](reference/README.md).

License: see [`LICENSE`](LICENSE) and [`NOTICE`](NOTICE).
