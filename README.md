# Claude Code for Termux

![Claude Code for Termux banner](assets/claude-code-termux-banner.png)

This script is for Android Termux only. It installs Claude Code from Anthropic's official repository and signed release path, then applies the compatibility patches required to run it on Termux `aarch64`.

On affected Android kernels, Claude Code's Bun runtime reaches a seccomp-trapped `pidfd_open` and exits with `Bad system call`. The installer compiles a dependency-free local shim that returns `ENOSYS` only for this trap, enabling Bun's fallback path.
## Install

Installation via npm is deprecated. Use the one-shot installer below in Termux:

```sh
pkg install -y git && git clone --depth=1 https://github.com/dextune/claude-code-termux.git "$HOME/claude-code-termux" && sh "$HOME/claude-code-termux/install-claude-code-termux.sh"
```

Or, if you already cloned this repository:

```sh
sh ./install-claude-code-termux.sh
```

```text
Claude Code for Termux
Secure installer for Android aarch64

Target version : 2.1.220
Platform       : linux-arm64
Install path   : .../versions/2.1.220
Launcher       : .../usr/bin/claude
```

## Version status

This repository is currently prepared and documented for:

- Claude Code version: `2.1.220`
- Release tag verified by the installer: `v2.1.220`
- Platform artifact: `linux-arm64`
- Installation status marker: this workflow is completed through `2.1.220`

You can test another release by setting `VERSION`, but this repository's default and documented version is `2.1.220`.

## What this installer does

Claude Code is published by Anthropic. The public GitHub repository is available at `https://github.com/anthropics/claude-code`, but the executable binary is not stored directly in that repository. The official installer path referenced by Anthropic downloads signed release metadata and the platform binary from Anthropic release endpoints.

This Termux installer keeps that trust path intact:

1. Installs required Termux packages.
2. Removes the deprecated npm-based Claude Code package if it is present.
3. Verifies that the official Anthropic GitHub tag `v2.1.220` exists.
4. Clones the official repository at that tag.
5. Confirms that the official README still references `https://claude.ai/install.sh`.
6. Downloads the official release manifest and signature.
7. Imports the Anthropic release signing key.
8. Verifies the signing key fingerprint.
9. Verifies `manifest.json.sig`.
10. Downloads the official `linux-arm64` Claude Code binary.
11. Checks the binary SHA256 checksum against the signed manifest.
12. Patches the ELF interpreter for Termux glibc.
13. Applies the Termux DNS resolver compatibility patch.
14. Installs the `claude` launcher wrapper.
15. Disables Claude Code auto-updates for this patched Termux installation.
16. Runs `claude --version` and confirms that it reports `2.1.220`.

## Requirements

- Android with Termux.
- `aarch64` or `arm64` CPU architecture.
- Network access to GitHub and Anthropic release endpoints.
- Enough storage for Termux packages, temporary downloads, and the Claude Code binary.

The script installs its own package dependencies through `pkg`, including `curl`, `git`, `jq`, `gnupg`, `glibc-runner`, and `patchelf-glibc`.
The shim source is part of this repository, so `curl ... | sh` is intentionally unsupported; install from a clone.

## Installer output

The installer displays a Claude Code-style terminal screen and numbered progress steps:

```text
Claude Code for Termux
Secure installer for Android aarch64

Target version : 2.1.220
Platform       : linux-arm64
Install path   : .../versions/2.1.220
Launcher       : .../usr/bin/claude

[01/12] Installing required Termux packages
         done: Required Termux packages are installed.

[12/12] Running installation verification
2.1.220 (Claude Code)
         done: Claude Code 2.1.220 is installed successfully.

Installation complete

Claude Code version 2.1.220 has been installed.
Command: claude
Path   : .../usr/bin/claude
```

## Installed files

Default paths:

- Launcher: `/data/data/com.termux/files/usr/bin/claude`
- Patched binary: `~/.local/share/claude/versions/2.1.220`
- Pre-DNS-patch backup: `~/.local/share/claude/versions/2.1.220.pre-dns-patch`
- Runtime shim: `~/.local/share/claude/versions/2.1.220.termux-syscall-shim.so`
- Claude settings: `~/.claude/settings.json`

If an existing launcher or binary is found, the installer creates a timestamped backup before replacing it.

## Verify installation

Run:

```sh
command -v claude
claude --version
```

Expected output:

```text
/data/data/com.termux/files/usr/bin/claude
2.1.220 (Claude Code)
```

## Troubleshooting

If `claude` reports `Cannot find module .../@anthropic-ai/claude-code/cli.js`, Termux is running a stale npm launcher or shell alias instead of the native binary. Run the installer from this repository, not from an unrelated repository such as `opencode-termux`:

```sh
cd /path/to/claude-code-termux
sh ./install-claude-code-termux.sh
unalias claude 2>/dev/null || true
hash -r
claude --version
```

The installer detects the stale launcher and the known npm shell alias, backs them up, and replaces the command with the native launcher at `/data/data/com.termux/files/usr/bin/claude`. `unalias` clears the already-loaded alias in the current terminal; newly opened terminals are fixed automatically. If the command still fails after a successful install, include the output of `command -V claude` and `sed -n '1,20p' "$(command -v claude)"` in the report.


You can also confirm the patched ELF interpreter:

```sh
glibc-runner /data/data/com.termux/files/usr/glibc/bin/patchelf \
  --print-interpreter ~/.local/share/claude/versions/2.1.220
```

Expected output:

```text
/data/data/com.termux/files/usr/glibc/lib/ld-linux-aarch64.so.1
```

## Uninstall

Use the one-shot uninstaller below in Termux:

```sh
sh "$HOME/claude-code-termux/uninstall-claude-code-termux.sh"
```

Or, if you already cloned this repository:

```sh
sh ./uninstall-claude-code-termux.sh
```

The uninstaller also displays a terminal screen and numbered progress steps:

```text
Claude Code for Termux
Uninstaller

Target version : 2.1.220
Install path   : .../versions/2.1.220
Launcher       : .../usr/bin/claude

[01/06] Removing deprecated npm-based Claude Code package
         done: npm package cleanup completed.

[06/06] Checking command availability
         done: claude command is no longer available.
```

By default, uninstall removes:

- `/data/data/com.termux/files/usr/bin/claude`
- `~/.local/share/claude/versions/2.1.220`
- `~/.local/share/claude/versions/2.1.220.pre-dns-patch`
- timestamped backups for this version
- the deprecated global npm package `@anthropic-ai/claude-code`, if present

By default, uninstall preserves:

- `~/.claude`
- `~/.claude.json`

## Remove user data

To remove Claude Code user configuration as well:

```sh
REMOVE_USER_DATA=1 sh "$HOME/claude-code-termux/uninstall-claude-code-termux.sh"
```

If you already cloned this repository:

```sh
REMOVE_USER_DATA=1 sh ./uninstall-claude-code-termux.sh
```

## Force launcher removal

The uninstaller only removes `/data/data/com.termux/files/usr/bin/claude` automatically when it appears to be the Termux-patched launcher created by this project. If the launcher was created by another method and you still want to remove it:

```sh
FORCE=1 sh "$HOME/claude-code-termux/uninstall-claude-code-termux.sh"
```

If you already cloned this repository:

```sh
FORCE=1 sh ./uninstall-claude-code-termux.sh
```

## Change version

The default version is `2.1.220`.

To test another version:

```sh
VERSION=2.1.220 sh "$HOME/claude-code-termux/install-claude-code-termux.sh"
```

Use this only when you are ready to validate the new release. A future version can fail if Anthropic changes tag naming, manifest schema, signing keys, binary layout, resolver behavior, or glibc requirements.

## Auto-update policy

The installer writes or updates:

```json
{
  "autoUpdates": false
}
```

This is intentional. Claude Code's own auto-update flow may replace the patched Termux binary with an unpatched official Linux binary. For this Termux workflow, update by running this installer again after validating the target version.

## Patch details

This project does not rebuild Claude Code and does not modify Claude Code source code. It downloads the official signed binary, verifies it, and then applies the minimal runtime compatibility changes needed for Termux.

See `INSTALLATION_DETAILS.md` for the technical installation and patch details.
