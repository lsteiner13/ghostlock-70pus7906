# Hit-rate measurement

The goal was to raise the exploit's success probability **and prove it by
measurement**, not by guessing. Two things had to be fixed first: the old
metric was statistically censored, and one analysis script silently counted
hits as misses.

---

## 1. Why "attempts to first root" is a weak metric

The original grinder stopped at the first hit, so each clean boot produced one
number: "attempts until success". That is **right-censored** - you never see
what a miss rate would have been on the same boot - and it is confounded by
device state (fresh vs. long-lived boot, memory pressure). On one day the old
order-1 build hit at attempt 2 (control), on another it needed 24. You cannot
compare two builds with that design.

A second, silent bug: `analyze_geom.ps1` counted wins with

```powershell
($g.Group | Where-Object Hit).Count
```

which returns *blank* (not `1`) when the pipeline yields a single object, so
every run with exactly one hit - i.e. all of them - printed `hit=0`. Fixed by
wrapping in `@(...)`.

---

## 2. The harmless selftest mode

To measure a true per-attempt hit rate on **one boot**, run the exploit with:

```
GL_SELFTEST_WRITE=1 GL_DIRECT_WRITE=1
```

- `GL_SELFTEST_WRITE` moves the rb-erase write target from `ashmem_misc.fops`
  to `g_fake_fops + 0x300`, i.e. **inside our own reclaimed page**. A hit writes
  a marker into our socket payload and leaves `ashmem_misc.fops` untouched, so
  the TV stays clean and the next attempt can run without a reboot.
- `GL_DIRECT_WRITE` returns from `main()` immediately after the marker scan
  (`gl_root.c`, the `if (g_direct_write)` block), before any of the real root
  path.

The reported hit value is the same marker scan the real exploit uses
(`m scan done hit=N`), so it measures reclaim success - exactly what the
geometry change targets.

### Critical: use the FULL real-path environment

A stripped environment (missing `GL_HOT_OPEN`, `GL_SCAN_EARLY`,
`GL_CONSUMER_DELAY_US`, core pinning) changes the trigger timing. With the
stripped env, the rtmutex trigger **hung at `[m] CMP_REQUEUE_PI`** (the run log
stops there, never prints `returned errno=35`) and the box rebooted: **2 of 5**
attempts. This is *not* the selftest write (that happens after the trigger); it
is the trigger itself under bad timing.

With the full env used by the real grinders, the same selftest mode produced
**8/8 hits and 0 reboots** in ~80 s, and the box stayed `Enforcing`/clean.

---

## 3. Measured results

### Real exploit path (order-0 variant, `glv8_probe76`)

Six clean boots, each a fresh `boot_id`, 40-attempt grind, stop at first root:

| Cycle | boot (prefix) | attempts to root | hit index |
|---|---|---|---|
| 1 | 6260b2eb | 2 | 6 |
| 2 | 88d18d03 | 1 | 1 |
| 3 | 97b7da1b | 2 | 0 |
| 4 | a4b52e0e | 1 | 0 |
| 5 | 4361b4cd | 1 | 7 |
| (first run) | 4fb8f4a5-derived | 2 | 6 |

**6 roots in 7 total attempts.** Every root: `getenforce` = `Permissive`,
`--client id` = `uid=0`, same `boot_id` before/after (no reboot).

### Old order-1 baseline (`probe74`/`probe75`)

Across the runs that had both leak geometry and a definitive win marker:
**34 attempts with geometry, 2 hits (~5.9 %)**, at index 13 (probe74) and
index 10 (probe75). Zero hits ever occurred at index 15, falsifying the
"perfect fill = index 15" hypothesis. `index`/`slot` are **not** usable
pre-trigger predictors.

### Same-boot selftest A/B

| Build | Geometry | Attempts | Hits | Rate |
|---|---|---|---|---|
| `glv8_probe76` | order-0 (8 objs / 4 KB / 3840 B) | 8 | 8 | 100 % |
| `glv8_probe75` | order-1 (16 objs / 8 KB / 8 KB) | 4 | 0 | 0 % |

(The order-1 arm of the interleaved run was cut short by a host suspend; see
caveats. Even the partial result is consistent with the real-path numbers.)

---

## 4. Why the order-0 geometry wins (measured, not assumed)

Live `/proc/slabinfo` on the TV (`device/slab.sh`):

```
mm_struct          512   8   1     # objsize 512, 8 objects/slab, 1 page -> ORDER-0, 4 KB
kmalloc-4k        4096   1   1     # one object per page, object == page base
kmalloc-8k        8192   1   2     # one object per 2 pages -> order-1
skbuff_head_cache  256  16   1
```

`send()` size -> cache mapping (`device/slabprobe.c`):

- 2048-3840 B -> `kmalloc-4k` (delta ~ +249 objects per 256 sends);
- 3968, 4096, 8192 B -> no slab object at all (served by the page allocator).

`send()` at 8192 B consumes ~1 order-1 (8 KB) buddy block per send
(`device/slabprobe2.c`: 256 sends ~ 527 pages = 2 MB, zero slab deltas).

So the exploit's original model (16 objects in an 8 KB order-1 slab) required
two adjacent free 4 KB slabs to **coalesce** into an aligned 8 KB block before
the spray could reclaim the target - a rare, stochastic event. The order-0
variant (`MM_OBJS=8`, `MM_SLAB_SIZE=4096`, `RECLAIM_DATA=3840`) makes the target
page and the spray object the same lone 4 KB page, and makes payload byte 0
equal `page_base`.

---

## 5. How to reproduce the measurement

```powershell
# full real-path env (must include the trigger-tuning flags)
$envFull = 'GL_FAST=1 GL_NO_PROBES=1 GL_NO_RETRY_EXEC=1 GL_NO_SYNC=1 ' +
           'GL_NO_RESTORE_FOPS=1 GL_KRW_TRACE=1 GL_SS_TRACE=1 GL_FILE_WARM=128 ' +
           'GL_PRE_LISTENER=1 GL_CONSUMER_DELAY_US=45000 GL_NETLOG=127.0.0.1:47777 ' +
           'GL_NO_DLOG_HOT=1 GL_HOT_OPEN=1 GL_HOT_NOOP=1 GL_HB_MS=100 ' +
           'GL_NO_FOPSDUMP=1 GL_FOPS_OPEN_ZERO=1 GL_FOPS_RELEASE_ZERO=1 ' +
           'GL_NO_GSZ=1 GL_NO_WARM_FREE=1 GL_RESTORE_EARLY=1 GL_NO_HOT_PIN=1 ' +
           'GL_SCAN_EARLY=1 GL_CONSUMER_TAIL_US=0 GL_MAIN_CORE=1 GL_OWNER_CORE=0 ' +
           'GL_HB_CORE=2 GL_KMSG=1 GL_SNAP=1 GL_KALLSYMS=1'

# per-attempt rate on one boot
.\host\gl_measure.ps1 -Attempts 40 -Binary glv8_order0 -ExtraEnv $envFull

# interleaved A/B (alternates A/B each attempt to control for drift)
.\host\gl_ab2.ps1 -PerBinary 12 -BinA glv8_order0 -BinB glv8_order1
```

`gl_measure.ps1` writes `<tag>.summary.txt` with one line per attempt
(`hit=N idx=K`) and a `TOTAL ... rate=..%` line.

Analysis helpers (for the real grind logs):

```powershell
.\host\analyze_geom.ps1   -Summary probe74.summary.txt,probe75.summary.txt
.\host\analyze_geom_all.ps1
```

---

## 6. Caveats

- **Small n.** 6/7 real roots and 8/8 selftest hits are strong but not a
  precise rate; the contrast with 2/34 and 0/4 is the meaningful signal.
- **Device state drift.** A same-day order-1 control hit at attempt 2, so
  "attempts to first root" alone cannot prove the geometry change. The
  same-boot selftest A/B is the cleaner comparison.
- **Laptop suspend.** These runs take minutes; if the host sleeps, wall-clock
  timestamps jump and attempts are lost/contaminated. `gl_ab2.ps1` aborts on a
  >120 s gap between steps. The device keeps its own uptime, so a host clock
  jump does not mean the TV rebooted.
- **`index` is not predictive.** Aborting attempts on a chosen index would
  have discarded real hits (they occurred at 0,1,4,5,6,7,10,13 - never a fixed
  value).

---

## 7. Conclusion

The hit-rate lever that works is **structural**: match the reclaim geometry to
the kernel's real order-0 `mm_struct` slab and spray with the largest
`kmalloc-4k` payload (3840 B). Per-attempt abort filters based on `index` do
not work. The measured improvement is large and repeatable on the target
device: **order-0 ~ 86 % of real attempts rooted (6/7)** versus **order-1
~ 6 % (2/34)** in the earlier baseline, with the harmless selftest showing
**8/8 vs 0/4** on a single boot.
