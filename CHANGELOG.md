# Changelog

## Unreleased — v1.1.0 development

- Preserve encrypted account and group data when loading fails.
- Stage encrypted account writes and retain an earlier backup before replacement.
- Treat ambiguous external Roblox process termination conservatively.
- Cancel watchdog reconnects when closing the application.
- Switch update discovery to the ItzRealFisher fork.
- Add Windows CI configuration for a statically linked WebView2 loader.

- Add normal account launch without a game target, plus selected-account player follow requests.
- Extend the Friends tab with join buttons, username entry and persistent favourite usernames.
- Follow requests use Roblox's own join path; no presence-based server discovery or permission bypass.
- Keep favourites in a separate file, without changing existing encrypted account data.

**Verification:** The previous updater commit passed Windows compilation and loader checks. The new launch features, updater installation/rollback and full Windows runtime compatibility still need verification. Development builds are uploaded as CI artifacts without publishing a stable release.
