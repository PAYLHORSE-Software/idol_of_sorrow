<h2><img src="res/idol.ico" width=64px align="middle">ABOUT</h2>

A non-matching build of [kfiv-decomp](https://github.com/Voicedrew11/kfiv-decomp), with conservative improvements akin to a 'community patch':

> 
> **Unlocked Framerate**
> 
> **Menu Restoration**
> 
> **Analog Controls**
> 
> **Mouse Camera**
> 
> **Freecam & Debugging Tools**
> 
> **Unification with JP**
> 

Alongside bugfixes and performance-related tweaks.

<h2><img src="res/crown.png" width=64px align="middle"> USAGE</h2>

**Requires `King's Field - The Ancient City (USA).iso` from your end.** (Undub version is fine too.)

Simply place the .iso in the same directory as `sorrow_patcher.exe` and run - that drops you a new .iso that you can use with your PS2 emulator of choice. Tested on [PCSX2](https://github.com/PCSX2/pcsx2).

For best results, use an overclocked EE Cycle Rate (Settings > Emulation in PCSX2).

Feature-specific usage instructions are in the [CHANGELOG](CHANGELOG.md).

<h2><img src="res/glove.png" width=64px align="middle"> BUILDING</h2>

Requires [ee-gcc 2.9-ee-991111-01](https://github.com/GirianSeed/ee-gcc/releases/tag/src-2.9-ee-991111-01)

Be warned that it's dated and a bit of a PITA to build correctly. This provides you with `ee-gcc`, `ee-as` and `ee-ld`.
The .jai build script[^1] assumes that you've installed those through WSL2 on Windows.

[^1]: A closed beta, so if you're jai-less see ``@@ ee-gcc args`` - that's all you really need for your own build script.

`jai build.jai - kfiv` compiles the PS2 ELF.

`jai build.jai - patcher` builds the ISO patcher.

The script generates two versions of the ELF: 

`kfiv.elf` which includes debug symbols, 

and `SLUS_203.18`, 

the latter being what ships with the patcher. 

The former can be used with the (very nifty) PCSX2 debugger [through the -elf command line arg](https://pcsx2.net/docs/advanced/cli).

<h2>CREDITS</h2>

**Voicedrew11** for the original decompilation.

**TheStolenBattenberg** for [ToolsForKFIV](https://github.com/TheStolenBattenberg/ToolsForKFIV)

**VHANTOMI** for [ps2-tim2-tool](https://github.com/PS2HomeDeveloper/ps2-tim2-tool)

**ps2dev** for their open-source IOP modules.

**FROM SOFTWARE** for King's Field, and with whom this project is in no way affiliated.