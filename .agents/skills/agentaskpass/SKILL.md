---
name: agentaskpass
description: Use agentaskpass as a sudo askpass helper on KDE Linux/Arch/Ubuntu with KWallet. Triggers on sudo -A, SUDO_ASKPASS, agentaskpass, ksshaskpass replacement, or privileged commands needing a password dialog.
---

# agentaskpass

A one-shot Qt `sudo -A` askpass helper (modelled on KDE's
`ksshaskpass`) that caches the sudo password in QtKeychain/KWallet
and **always shows a confirmation dialog** pre-filled (masked) with
the cached password.

## Setup

Install the binary (release tarball, `.pkg.tar.zst`, or `.deb` from
https://github.com/ronnyf/agentaskpass/releases), then:

```sh
export SUDO_ASKPASS=/usr/bin/agentaskpass
sudo -A <command>
```

Every call shows the dialog: **Enter** accepts the pre-filled
password, editing replaces it, **Cancel** fails closed (exit 1).
"Remember password" (checked when a cached value exists) stores or
deletes the wallet entry.

## Rules for agents

- The dialog **always appears** — it never silently reuses the
  password. Give it a long timeout and wait for the user to confirm.
- **Never retry a failed `sudo -A` blindly**: three bad passwords
  trigger `pam_faillock` and lock sudo for ~10 minutes. Ask the user
  whether they entered the correct password first.
- `agentaskpass` is **sudo-only** (wallet key `sudo`). Do not point
  `SSH_ASKPASS` at it — use `ksshaskpass` for `ssh-add`.
- Preserve `DISPLAY`/`WAYLAND_DISPLAY`; without a session bus the
  dialog cannot appear.
- The wallet unlocks at login via `pam_kwallet5` only if the wallet
  password equals the login password; otherwise a kwallet unlock
  prompt appears first. Locked wallet = no cached password, but the
  dialog still works (user types it).

## Troubleshooting

- No dialog: check `SUDO_ASKPASS` is exported and executable, and
  that a Wayland/X11 session is present.
- "Remember password" checkbox missing: QtKeychain is unavailable
  (no `ksecretd`/KWallet backend) — the dialog still works, nothing
  is cached.
- Build from source (Arch): `pacman -S cmake qt6-base qtkeychain-qt6`,
  then `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release &&
  cmake --build build -j`.

## Trade-off

The password is remembered in the (encrypted) wallet for the whole
unlocked session, including after `sudo -k` — but every use is
visible and confirmed. Own machine only.
