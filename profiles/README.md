# Profiles

`ph0m_200715.conf` is the runtime profile for the target TV
(`PH0M_EA_T32`, kernel `4.19.195-ab200715`). `ph0m_200715.device.conf` is a
copy kept under the original short name; they are byte-identical.

The exploit selects a profile by matching the `match.*` fields against the live
device and then loading the `address.*` / `offset.*` values. A profile that does
not match all of these is rejected:

- `match.ro.product.device`
- `match.ro.build.fingerprint`
- `match.ro.build.version.incremental`
- `match.uname.release`
- `match.uname.machine`

`exploit.path` must be exactly `configfs-mm-reclaim-v1`.

## Key groups

- `address.*` - kernel symbol addresses for this exact build.
- `offset.*` - struct field offsets (`task_struct`, `cred`, `file_operations`,
  `configfs_buffer`, and the PI/rtmutex fields).
- `exploit.*` - core pinning and trigger delay.
- `stamp.*` - stack depths used to place the forged waiter (verified at runtime).
- `futex.*` - hash parameters used by the `mm_struct` address leak.
- `layout.*` - ARM32 `struct page` size and direct-map offset.
- `analysis.*` - integrity anchors; `analysis.kernel_sha256` is a real
  measurement of the live kernel.

## Warnings

- These addresses are **firmware-specific**. Do not copy them to another build.
- `address.selinux_enforcing` is the address of `struct selinux_state`, not a
  standalone boolean. See `docs/DEVICE_PROFILE.md` and the SELinux section of
  `docs/HOW_IT_WORKS.md` before changing anything near it.
- Validate a new profile with `--check-profile` before triggering.

See `docs/DEVICE_PROFILE.md` for how each value was derived and how to rebuild
the profile for a different firmware.
