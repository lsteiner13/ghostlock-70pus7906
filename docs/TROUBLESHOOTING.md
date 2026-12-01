# Troubleshooting

Every item below was actually hit while developing this on the target TV.

---

## `--client` prints `connect @ghostlock_root failed: Connection refused`

You are not root yet (or the root daemon is not running), so `--client` cannot
do anything - including reading a file. While unrooted, read device files with
plain adb:

```powershell
adb shell cat /data/local/tmp/gl/foo.log
# NOT:  \data\local\tmp\gl\glv8.exe --client 'cat ...'
```

`--client` only works **after** a successful root.

---

## The process hangs at `[m] CMP_REQUEUE_PI` and the TV reboots

The rtmutex trigger hung. This happened when the environment was missing the
trigger-tuning flags used by the real grinders - specifically `GL_HOT_OPEN`,
`GL_SCAN_EARLY`, `GL_CONSUMER_DELAY_US` and the core pinning. With the full
environment the trigger did not hang in the measured runs.

Fix: run with the full real-path env (see `docs/REPRODUCE.md` sec. 9), not a
stripped one. If it still happens repeatedly, the box is likely under memory
pressure; `am kill-all` and `pm trim-caches <large>` first.

---

## A hit succeeded but the next attempt behaves strangely

A hit leaves `ashmem_misc.fops` pointing into the exploit's reclaim page. Any
new attempt's "hot open" can then succeed against that **old** page, setting a
spurious `g_hit_ok`, and the process may idle/hold forever. The box is "dirty".

Fix: **reboot** before the next attempt. Never `pkill`/`kill -9` a live
instance: that frees the page the kernel still points at. The grinders use
`-RebootWhenDirty` for exactly this reason.

---

## `pidof` is not empty, don't know whether it's stuck

Check without disturbing it:

```bash
cat /proc/<pid>/wchan
cat /proc/<pid>/stat        # 3rd field = state
```

- `wchan=sys_pause` with `g_hit_ok=1` means a live hit holding its page: leave
  it alone (or reboot if you want to restart).
- `wchan` inside `do_futex`/`rt_mutex` with no post-trigger log line means a
  hung trigger: the usual remedy is a reboot, because the task will not exit.

---

## adb goes `offline` / `device not found`

- `adb kill-server; adb start-server; adb connect <ip>:5555`.
- The TV may have rebooted or gone to standby. Give it ~60-90 s after boot
  before running anything (`getprop sys.boot_completed` = `1` and uptime > 60 s).
- A trigger race can reset the box with no marker; that is a known failure
  mode, not necessarily your build.

---

## Host timestamps jump by hours / attempts are missing

The laptop slept. The **device** keeps its own uptime, so a host clock jump is
not a TV reboot. `gl_ab2.ps1` aborts a run when it sees a >120 s gap between
steps. Re-run after waking; do not trust a summary that spans a suspend.

---

## `getenforce` is still `Enforcing` after a claimed root

- A root obtained while `selinux_state` is untouched is *enforcing* root: it
  cannot read block devices (`Permission denied` even as uid 0). Check by
  opening a block device as root; if that fails, the SELinux write did not
  happen.
- The exploit refuses the write if the live layout is not the expected one and
  logs `[perm] unexpected ...; NOT touching it`. Do **not** force it - a wrong
  write to `initialized` reboots the TV.

---

## RAM pressure / OOM warnings

The TV runs close to OOM (MemFree often ~30-60 MB, swap heavily used). Before a
grind:

```bash
adb shell "am kill-all"
adb shell "pm trim-caches 4000M"
```

The exploit lowers its own OOM score, but heavy vmscan during the trigger can
perturb slab geometry and reduce the hit rate.

---

## Build fails: `arm-none-linux-gnueabihf-gcc` not found

Pass the full path:

```powershell
.\host\build.ps1 -Compiler 'C:\arm-toolchain\...\bin\arm-none-linux-gnueabihf-gcc.exe'
```

The build must be `-static`; the TV's `shell` domain cannot load arbitrary
shared objects reliably from `/data`.

---

## The exploit builds but `--check-profile` rejects the profile

The `match.*` fields must equal the live device, and `exploit.path` must be
exactly `configfs-mm-reclaim-v1`. Re-read `getprop` values and update the
profile; see `docs/DEVICE_PROFILE.md`.
