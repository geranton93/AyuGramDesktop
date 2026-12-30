# AyuGram

![AyuGram Logo](.github/AyuGram.png) ![AyuChan](.github/AyuChan.png)

[ English  |   [Русский](README-RU.md) ]

## Features

- Full ghost mode (flexible)
- Messages history
- Anti-recall
- Font customization
- Streamer mode
- Local Telegram Premium
- Translator
- Media preview & quick reaction on force click (macOS)
- Enhanced appearance

And many more. Check out our [Documentation](https://docs.ayugram.one/desktop/).

<h3>
  <details>
    <summary>Preview</summary>
    <table>
      <tr>
        <td><img src='.github/demos/demo1.png' width='268' alt='Preferences'></td>
        <td><img src='.github/demos/demo2.png' width='268' alt='AyuGram Options'></td>
        <td><img src='.github/demos/demo3.png' width='268' alt='Message Filters'></td>
      </tr>
      <tr>
        <td><img src='.github/demos/demo4.png' width='268' alt='Appearance'></td>
        <td><img src='.github/demos/demo5.png' width='268' alt='Chats'></td>
      </tr>
    </table>
  </details>
</h3>

## Downloads

The canonical binaries for this fork are published in the [latest stable fork release](https://github.com/geranton93/AyuGramDesktop/releases/latest).
Use the [full releases list](https://github.com/geranton93/AyuGramDesktop/releases) when you intentionally want to test a beta or pre-release.
The fork-specific updater trusts only releases from `geranton93/AyuGramDesktop`.

| Platform | Published build |
| --- | --- |
| macOS 12 or newer, Apple Silicon | Yes |
| macOS, Intel | Not yet, [build it yourself](docs/building-mac.md) |
| Windows x64, x86, ARM64 | Not yet, [build it yourself](docs/building-win.md) |
| Linux x64 | Not yet, [build it yourself](docs/building-linux.md) or use a community package below |

### Windows

There is no published Windows build of this fork yet. Winget and Scoop packages are community-maintained, they install
a different AyuGram build without the changes and the updater of this fork.

#### Self-built

Follow the [fork build guide](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-win.md) if you want to
build by yourself.

### macOS

#### Fork release

Download the `.dmg` from the [latest stable fork release](https://github.com/geranton93/AyuGramDesktop/releases/latest),
open it, and drag AyuGram to `Applications`. The published build is for Apple Silicon and macOS 12 or newer.

With the [GitHub CLI](https://cli.github.com/), it can be downloaded with:

```bash
gh release download --repo geranton93/AyuGramDesktop --pattern '*.dmg' --dir "$HOME/Downloads"
open "$HOME/Downloads"/*.dmg
```

The build is not signed with an Apple Developer ID and not notarized, so macOS blocks it on first launch.
To allow it, try to open AyuGram once, then press "Open Anyway" in System Settings, Privacy & Security.
The checksums are published next to the build in the release.

The Homebrew cask is community-maintained and is not published by this fork.

#### Self-built

Follow the [macOS build guide](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-mac.md) to build from source.

### Linux x64

There is no published Linux build of this fork yet. Use the [Linux build guide](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-linux.md)
or one of the community packages below.

### Arch Linux

The following Linux packages are community-maintained. They are convenient installation options, but they are not controlled by this
fork and may not use the fork-specific updater. For the fork itself, build from source.

#### From source (recommended)

Install `ayugram-desktop` from [AUR](https://aur.archlinux.org/packages/ayugram-desktop).

#### Prebuilt binaries

Install `ayugram-desktop-bin` from [AUR](https://aur.archlinux.org/packages/ayugram-desktop-bin).

Note: these binaries aren't officially maintained by us.

### NixOS

#### Flake (recommended)

Install `ayugram-desktop` from [ndfined-crp/ayugram-desktop](https://github.com/ndfined-crp/ayugram-desktop)

#### Nixpkgs

Install `ayugram-desktop` from [nixpkgs](https://search.nixos.org/packages?channel=unstable&show=ayugram-desktop)

### ALT Linux

[Sisyphus](https://packages.altlinux.org/en/sisyphus/srpms/ayugram-desktop/)

### Gentoo Linux

See [this repository](https://codeberg.org/OverLessArtem/ayugram-ebuild-gentoo) for installation manual.

### Void Linux
See [this repository](https://codeberg.org/OverLessArtem/ayugram-template-void) for installation manual.

### EPM

`epm play ayugram`

### Fedora

From [RPM Fusion](https://admin.rpmfusion.org/pkgdb/package/free/ayugram-desktop/) repository.

```bash
dnf install ayugram-desktop
```

### Any other Linux distro

Flatpak: https://github.com/0FL01/AyuGramDesktop-flatpak

Or follow the [fork build guide](https://github.com/geranton93/AyuGramDesktop/blob/dev/docs/building-linux.md).

## Development quality gates

Enable the repository-managed pre-commit hook once in this checkout:

```bash
git config --local core.hooksPath .githooks
```

It checks the exact staged snapshot for credential artifacts, runs Gitleaks,
validates changed workflows and scripts, parses changed Python/JSON/XML files,
checks updater trust material, scans changed dependency manifests with OSV-Scanner,
and runs focused updater tests when those files change. See the [local quality-gate plan](Telegram/build/quality/README.md)
for installation, optional analyzers, and the full verification mode.

## Donation

Enjoy using **AyuGram**? Consider sending us a tip!

[Here's available methods.](https://docs.ayugram.one/donate/)

## Credits

### Telegram clients

- [Telegram Desktop](https://github.com/telegramdesktop/tdesktop)
- [Kotatogram](https://github.com/kotatogram/kotatogram-desktop)
- [64Gram](https://github.com/TDesktop-x64/tdesktop)
- [Forkgram](https://github.com/forkgram/tdesktop)

### Libraries used

- [JSON for Modern C++](https://github.com/nlohmann/json)
- [SQLite](https://github.com/sqlite/sqlite)
- [sqlite_orm](https://github.com/fnc12/sqlite_orm)
- [androidx sources](https://github.com/androidx/androidx)
- [zxcvbn-c](https://github.com/tsyrogit/zxcvbn-c) (MIT)

### Icons

- [Solar Icon Set](https://www.figma.com/community/file/1166831539721848736)

### Bots

- [TelegramDB](https://t.me/tgdatabase) for username lookup by ID (until closing free inline mode at 2 April 2026)
