# agentaskpass

A `sudo -A` askpass helper, modelled on KDE's `ksshaskpass`: a one-shot
Qt process (no daemon, no socket, no polling) that stores the sudo
password in **QtKeychain / KWallet** and always shows a dialog
pre-filled (masked) with the cached password.

## Install

Prebuilt artifacts for the release are on the
[releases page](https://github.com/ronnyf/agentaskpass/releases):

Arch / KDE Linux (pacman package):

```sh
sudo pacman -U agentaskpass-<version>-1-x86_64.pkg.tar.zst
export SUDO_ASKPASS=/usr/bin/agentaskpass
sudo -A pacman -Syu
```

Or build from the AUR-style recipe in [`packaging/arch/PKGBUILD`](packaging/arch/PKGBUILD)
(`makepkg -si` in a clone of this repo).

Debian / Ubuntu (apt package, built for Ubuntu 24.04):

```sh
sudo apt install ./agentaskpass_<version>-1_amd64.deb
export SUDO_ASKPASS=/usr/bin/agentaskpass
sudo -A apt update
```

Plain tarball (Arch):

```sh
sudo tar -xzf agentaskpass-<version>-x86_64.tar.gz -C /
export SUDO_ASKPASS=/usr/bin/agentaskpass
sudo -A pacman -Syu
```

## Build from source

Requires Qt 6 (Widgets) and QtKeychain — on KDE Linux / Arch:
`sudo pacman -S cmake qt6-base qtkeychain-qt6`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
export SUDO_ASKPASS=$PWD/build/agentaskpass
sudo -A pacman -Syu
```

Every call shows the dialog: **Enter** accepts the pre-filled
password, editing replaces it, **Cancel** fails closed. "Remember
password" (checked when a cached value exists) stores/deletes the
entry in the wallet.

## How it works

1. `ReadPasswordJob` (QtKeychain) fetches the cached password from
   the wallet — unlocked at login via `pam_kwallet5` (PBKDF2 of the
   login password, `ksecretd --pam-login`), so no extra unlock prompt
   when the wallet password equals the login password.
2. A masked `QLineEdit` dialog, pre-filled from the wallet, core
   dumps disabled while it is shown.
3. On accept, `WritePasswordJob` (or `DeletePasswordJob` if
   unchecked) updates the wallet; the password goes to stdout only.

Session lifetime is the wallet's job: locked on logout / session
lock by `kwalletd`, not by a custom daemon.

## Trade-off

The password is *remembered* in the (encrypted) wallet for the whole
unlocked session, including after `sudo -k` — but every use is
visible and confirmed in the dialog. Own machine only.

## Releasing

Bump the version in `CMakeLists.txt`, `packaging/arch/PKGBUILD` and
`debian/changelog` in one commit, tag it `vX.Y.Z`, and push the tag.
The release workflow builds the tarball, `.pkg.tar.zst` and `.deb`.
Afterwards, pin the real `sha256sums` in the PKGBUILD (hash of the
GitHub tag archive) and regenerate `packaging/arch/.SRCINFO` with
`makepkg --printsrcinfo` — the hash cannot be in the tagged commit,
which it covers.

## License

LGPL-3.0-or-later — see [LICENSE](LICENSE).
