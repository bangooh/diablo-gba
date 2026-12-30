## Multiplayer fixes

- When a player joins, **SYNCING PARTY** and **PARTY UPDATED** now use the info panel. The messages clear without leaving letters behind or covering part of the health globe. Item names, targets and travel prompts take priority.
- After a temporary GBA Wireless Adapter error, the client checks that it still has its original player slot before sending another response.
- If a client times out waiting for input during play or loses its slot, **CONNECTION LOST** offers two choices. This covers the timeout previously reported as **S23 E09**. Other protocol errors still have their own checks.

## After a disconnect

| Button | What happens |
| --- | --- |
| **A** | Save your hero locally and exit. |
| **SELECT** | Return to the title without overwriting your existing save. Open **Multiplayer** and press **SELECT** again to try **Rejoin Game**. |

The host must still be playing and your slot must be available. If you choose SELECT and cannot rejoin, you may lose unsaved progress.

## Compatibility and testing

Use **0.9.8.1 on every GBA**. Back up your .sav first. Save formats are unchanged from 0.9.8.0. Standard uses 128 KiB Flash and EZ-Flash IV uses banked SRAM. Saving on EZ-Flash Omega DE Rev. B remains under investigation.

Both editions were built and tested in emulation. Standard passed 20 simulated cable and wireless multiplayer scenarios and six cold-reload checks. We also simulated a lost connection and tested both exit paths. Testing on physical Wireless Adapters is still needed.

[Source ZIP](https://github.com/bangooh/diablo-gba/archive/refs/tags/v0.9.8.1.zip) · [Build instructions](https://github.com/bangooh/diablo-gba/blob/v0.9.8.1/docs/BUILDING.md)

Build with Zig 0.13.0, the Arm GNU toolchain including C++ and your own supported DIABDAT.MPQ. This release contains source only. Game assets, ROMs and save files are excluded.

Thanks to DevilutionX, Team Mupung and Rodrigo Alfonso for gba-link-connection.
