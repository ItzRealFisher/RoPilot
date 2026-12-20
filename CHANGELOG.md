# RoPilot v1.1.4

- Fix incorrect Invalid Cookie statuses caused by timeouts, rate limits, service errors, or malformed responses. Only an HTTP 401 from Roblox's authenticated-user endpoint marks an offline session invalid.
- Preserve running process associations and pending launches during background checks.
- Recheck sessions manually from Quick Launch; report valid, rejected and inconclusive checks.
- Do not label authentication-ticket or CSRF failures as invalid sessions without a separate authentication rejection.
- Keep account storage format and encryption unchanged. This cannot restore genuinely revoked sessions or moderated accounts.

---

# RoPilot v1.1.3

- Add "Join ItzOnlyFisher" for the selected offline account.
- Add "Join all to ItzOnlyFisher" with an eligible-account count and the existing serialized launch mechanism.
- Skip the target account, already running/launching accounts, pending rejoins and invalid sessions; no existing Roblox window is terminated.
- Continue respecting Roblox join permissions and server capacity.
- Preserve account storage, encryption, per-account graphics and anti-AFK settings. No change to anti-AFK implementation.
- Live join and updater behavior require Windows runtime testing.

---

# RoPilot v1.1.2

- Add a visible Quick Launch panel to the main Accounts page with an account selector, normal launch, Place ID, private server and username modes.
- Add a direct Friends shortcut and favourite-player controls on the Accounts page; keep existing per-account controls.
- Display current and latest versions, a manual update check, and an install button when a verified update is available.
- Make update check failures visible rather than silently showing no update.
- Preserve the account storage, encryption, settings and existing layout. Keep the new executable in the original RoPilot folder and back up that folder before upgrading.

Windows CI checks compilation and executable dependencies. Live Roblox launches and self-update installation/rollback are not yet runtime-tested.

---

# RoPilot v1.1.1

Patch release following v1.1.0.

- Add clearly labelled one-off Roblox, Place ID, private-server and username launch controls to the selected account's Friends tab.
- Add editing and removal of favourite usernames without altering account storage.
- Display current and latest versions; offline update checks do not block startup.
- Report updater failures, retain the launch working directory through restart, and avoid restoring a stale executable backup if an update fails before replacement.
- Serialize account file operations and refuse to overwrite unreadable or invalid account data. Preserve legacy launch preferences; keep encryption unchanged.
- Stage and back up settings writes, retaining unknown existing settings and refusing to overwrite unreadable settings.
- Preserve explicit Place ID, private-server and job targets for auto-rejoin. Ambiguous external exits are treated as intentional stops unless crash evidence exists. Follow-player joins are deliberately excluded from automatic rejoin to avoid following a player to a different server.
- Preserve anti-AFK, resource optimisation and existing interface.

Download RoPilot.exe and SHA256SUMS.txt. Read [UPGRADING.md](https://github.com/ItzRealFisher/RoPilot/blob/main/UPGRADING.md) before upgrading.

Windows CI checks compilation and loader dependencies before release. Actual Windows launch, saved-account compatibility, crash recovery and updater rollback require end-to-end runtime tests; do not rely on an untested upgrade without backups. The executable is unsigned and requires the Microsoft Edge WebView2 Runtime.

---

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
