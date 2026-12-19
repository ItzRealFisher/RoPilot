<p align="center">
  <img src="res/Header%20RoPilot.png" alt="RoPilot Header" width="100%">
</p>

RoPilot is a fun little side project I put together mostly through vibe coding! It's designed to be a modern, lightweight, and sleek alternative to the Roblox Account Manager (RAM).

And yes, this project is **100% open-source**! Feel free to dig into the code, fork it, modify it, or just use it as is.

## Screenshots
<p align="center">
  <img src="res/Preview%201.png" width="49%">
  <img src="res/Preview%202.png" width="49%">
</p>

## What is it?
At its core, RoPilot is a multi-instance account manager for Roblox, built entirely in C++. Basically, it lets you safely store your accounts, organize them, and launch as many of them as you want at the exact same time as your PC can handle!

### Why use RoPilot?
- **Quick join:** Open the selected account's Friends tab for normal Roblox launch, Place ID, private server, username and saved favourite controls. Roblox permissions still apply.
- **True Multi-Instancing:** Play on multiple accounts simultaneously! It bypasses Roblox's single-client limit natively, meaning you can launch as many accounts as your PC can physically handle.
- **Smart Account Management:** Your accounts are safely encrypted and saved locally. It features auto-backups to prevent data loss and even checks if your cookies are expired in the background.
- **Utility Dashboard:** A super handy hub where you can check account details (like age and Premium status), change your Display Name, swap outfits in seconds, and many more!
- **Advanced Launching:** Launch directly into specific games using a Place ID or a Private Server link. You can also force Roblox to join low-player servers or boot up with the lowest graphics settings to save your computer's resources.
- **Social Manager:** See your entire friend list and clean it up quickly with the Bulk Unfriend tool.
- **Instant Kill Switch:** Need to close all your accounts immediately? Press one button, and it forcefully terminates every active Roblox process in a split second.
- **Group Sorting:** Keep your workspace clean by organizing your accounts into custom folders (like "Mains", "Alts", "Bots").
- **Privacy Mode:** Streaming or recording? Toggle this on to censor your Username and User ID from the interface.
- **Modern & Snappy UI:** Built on WebView2, the interface is super smooth. It features smooth animations, Dark & Light modes, English & Indonesian language support, custom UI scaling, and custom fonts.
- **Resource Optimizer:** Automatically limits the CPU usage of Roblox clients running in the background so your PC doesn't catch on fire.

## How to Get Started
1. Grab the latest version from the [Releases page](../../releases/latest).
2. Download `RoPilot.exe` and optionally verify the SHA-256 checksum in `SHA256SUMS.txt`.
3. Run `RoPilot.exe` from its own folder. The WebView2 Runtime is required, but the separate loader DLL is not needed for v1.1.0.

## Adding Your First Account
1. Click the **Add Account** button.
2. Paste your `.ROBLOSECURITY` cookie, or just log in directly through the built-in browser.
3. You're done! RoPilot will instantly fetch your username, display name, and avatar.

## Compiling it Yourself
If you're a developer and want to build it from scratch:
1. Make sure you have Visual Studio 2022 (or 2026) Build Tools installed, specifically the "Desktop development with C++" workload.
2. Open the Developer Command Prompt.
3. Run `build.bat` and let it do its thing.

## VirusTotal & False Positives
You can check out the latest VirusTotal scan for the executable here: **[VirusTotal Scan Results](https://www.virustotal.com/gui/file/3eec35dd66983ea9d4d92fa69ed05b3824bbc0c5df83f4578343edb89ba8c83b)**

Some antiviruses may flag RoPilot as suspicious. Investigate any alert and verify the executable before running it; a detection should not automatically be assumed to be a false positive. This happens because:
1. RoPilot is a brand new, unsigned executable (Code Signing Certificates are expensive!).
2. It interacts with other running processes on your computer to bypass Roblox's limits and optimize your CPU usage. 
3. It uses local encryption (like DPAPI and AES-GCM) to keep your account cookies safe, which is a technique sometimes used by actual malware, confusing the AI.

Since the whole project is open-source, you can always read the code yourself or compile it on your own machine for total peace of mind.

## Credits
This project wouldn't exist without the original [Roblox Account Manager (RAM)](https://github.com/ic3w0lf22/Roblox-Account-Manager/). Huge thanks to ic3w0lf22 and all their contributors for the massive inspiration!

## Contact & Support
If you run into any weird bugs, have feature ideas, or just want to chat, feel free to reach out!

**Discord:** `vxxn.`

## Fisher fork

This fork is developed at [ItzRealFisher/RoPilot](https://github.com/ItzRealFisher/RoPilot). The original developer is [NotVeen](https://github.com/NotVeen/RoPilot); existing credits and GPL-3.0 remain in place.

See [Releases](../../releases) for downloadable builds, [UPGRADING.md](UPGRADING.md) for safe upgrades and [CHANGELOG.md](CHANGELOG.md) for changes and runtime verification limitations.
