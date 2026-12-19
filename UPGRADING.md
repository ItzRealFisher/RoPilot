# Safe upgrade procedure

RoPilot stores encrypted account data in the working directory as `accounts.json`, with `accounts.json.bak`. It also stores `settings.json`.

**Before trying any development build:**
1. Close RoPilot and Roblox.
2. Make an offline copy of **both** `accounts.json` and `accounts.json.bak` (when present), plus `settings.json`. Keep these away from public repositories and cloud shares; account files contain active authentication cookies, even when encrypted.
3. Preserve the same Windows user profile for DPAPI-backed data and retain the master password if enabled.
4. Keep the original executable and loader DLL together in a separate folder.
5. Do not replace your working version with an unverified development build, especially if you have an account you cannot log into again.

The in-development account loader now leaves the original ciphertext untouched on a failed load. The storage encryption scheme has not been migrated. A verified `v1.1.0` executable has **not** been released.
