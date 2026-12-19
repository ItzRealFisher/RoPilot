# RoPilot v1.1.0

## What's new

- Open Roblox normally with no game destination configured.
- Launch into games by Place ID or private server link.
- Join a friend from the selected account's Friends tab or enter a Roblox username.
- Save favourite usernames and quick-join them in later sessions.
- Player joining respects Roblox's own access and privacy rules.
- Retain the existing account manager layout and encrypted account storage.
- Preserve existing encrypted account data and backup on loading and save failures.
- Improve shutdown and watchdog behaviour.
- Add SHA-256-verified executable downloads and startup rollback support to the updater.
- Build a standalone Windows executable with a statically linked WebView2 loader.

## Installation

Download `RoPilot.exe` and optionally verify it against `SHA256SUMS.txt`. The Microsoft Edge WebView2 Runtime is still required; a separate WebView2Loader.dll is not. Back up account and settings files before upgrading. See [UPGRADING.md](https://github.com/ItzRealFisher/RoPilot/blob/main/UPGRADING.md).

## Verification and known limitations

The Windows CI pipeline checks compilation and executable dependencies before publishing. Live Roblox launch/join behaviour and the updater installation and rollback paths have not yet been end-to-end tested. The executable is unsigned. Do not disable security protections to run it.
