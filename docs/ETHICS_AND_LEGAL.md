# Ethics, legality, and safety

This repository contains working kernel-exploit code for a specific consumer TV.
It is published for **authorized security research and repair of hardware you
own**.

## Do

- Run it only on a TV you own, or one you have explicit written permission to
  test.
- Keep a way to recover the device (e.g. the vendor firmware) before you start.
- Treat any device data you extract as sensitive: it can contain device keys,
  certificates, and personal data.
- Report the vulnerability to the vendor and coordinate disclosure if you
  intend to publish findings.

## Do not

- Run it on a device you do not own or are not authorized to test.
- Use it to bypass content protection, DRM, or paid services.
- Redistribute firmware or keys you do not have the right to share.
- Present this as a "jailbreak" service for third parties.

## Risks

- The exploit writes kernel memory and clears SELinux enforcing. A wrong
  address or a corrupted `selinux_state.initialized` field **reboots the TV**;
  worse mistakes can brick it or corrupt eMMC.
- There is no warranty of any kind. You assume all risk.
- A successful root with SELinux permissive materially weakens the device's
  security. Reboot to restore a clean state when you are done, and do not leave
  the root daemon exposed on an untrusted network.

## Vulnerability handling

The bug is tracked as **CVE-2026-43499**. If you are the vendor or a
coordinator and want changes to this repository, open an issue.

By using this software you confirm that you have the legal right to modify the
device you are using it on.
