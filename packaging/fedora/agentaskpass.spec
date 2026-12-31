Name:           agentaskpass
Version:        1.0.6
Release:        1%{?dist}
Summary:        sudo -A askpass helper for KDE (QtKeychain/KWallet)

License:        LGPL-3.0-or-later
URL:            https://github.com/ronnyf/agentaskpass
Source0:        https://github.com/ronnyf/agentaskpass/archive/refs/tags/v%{version}.tar.gz
# sha256 of the v1.0.6 tag archive (same value pinned in the AUR PKGBUILD)
# Checksum (sha256): 677cba4428181c5d2ca8da6a2d3c014d7c4a2bef898584e28f7f9e19b982aff8

BuildRequires:  cmake
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qtkeychain-qt6-devel
Requires:       qtkeychain-qt6
Requires:       qt6-qtbase

%description
A one-shot Qt process, modelled on KDE's ksshaskpass, that stores the
sudo password in QtKeychain/KWallet and always shows a dialog
pre-filled (masked) with the cached password.

%prep
%autosetup -n %{name}-%{version}

%build
%cmake -DCMAKE_BUILD_TYPE=Release
%cmake_build

%install
%cmake_install

%files
%license LICENSE
%doc README.md
%{_bindir}/agentaskpass

%changelog
* Mon Dec 31 2026 Ronny F. <ronnyf@icloud.com> - 1.0.6-1
- Initial COPR packaging
