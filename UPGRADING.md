# Safe upgrade procedure

RoPilot stores encrypted account data in the working directory as `accounts.json`, with `accounts.json.bak`. It also stores `settings.json`.

**Before upgrading to v1.1.x:**
1. Close RoPilot and Roblox.
2. Make an offline copy of **both** `accounts.json` and `accounts.json.bak` (when present), plus `settings.json`, `settings.json.bak` and `favourites.json` when present. Keep these away from public repositories and cloud shares; account files contain active authentication cookies, even when encrypted.
3. Preserve the same Windows user profile for DPAPI-backed data and retain the master password if enabled.
4. Keep the original executable and loader DLL together in a separate folder.
5. Test the new executable before relying on it, especially if you have an account you cannot log into again.

The account loader leaves the original ciphertext untouched on a failed load. The storage encryption scheme has not been migrated. Windows compilation is checked by CI, but live launches and the self-update rollback path still require runtime testing. Keep backups in a private offline location. The normal settings and account encryption formats have not changed. Closing to the tray leaves RoPilot running; choose Exit to cancel all pending rejoins.
