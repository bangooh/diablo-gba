## Join a game in progress

Start a multiplayer game solo and let friends join when they are ready. Up to four players can play together. Use 0.9.8.0 on every console and use the same connection type across the party.

| Multiplayer menu | Action |
| --- | --- |
| A · Create Game | Host a new session. Other players can join later. |
| START · Join Game | Join a running game with an available slot. |
| SELECT · Rejoin Game | Try to reclaim your slot after a disconnect. |
| R · Create Game with CPU Party | Start with three CPU companions. A joining player can take a CPU slot. |

The menu shows **WIRELESS** when it detects a GBA Wireless Adapter. **LINK CABLE** is the fallback, even when no cable is attached. Each player sees only their own attack target highlighted in the single-player colors. Target highlighting uses no extra network traffic.

## Rendering and saves

- The build now computes which actor tiles contain visible pixels, reducing work during crowded fights.
- **Back up your .sav before updating.** Standard uses 128 KiB Flash. It can read valid v131 saves and writes v132, which skips unvisited floors during checksum calculations. The two-bank protection remains in place.
- EZ-Flash IV retains its separate banked SRAM driver. Saving on EZ-Flash Omega DE Rev. B remains under investigation.

## Validation and source

Both editions were built and their multiplayer menus checked in emulation. Standard passed 20 simulated cable and wireless scenarios and six cold-reload checks. Physical multiplayer and flashcart testing are still needed.

[Download the source ZIP](https://github.com/bangooh/diablo-gba/archive/refs/tags/v0.9.8.0.zip) · [Build instructions](https://github.com/bangooh/diablo-gba/blob/v0.9.8.0/docs/BUILDING.md)

Build with Zig 0.13.0, the Arm GNU toolchain including C++ and your own supported DIABDAT.MPQ. This release contains source only. Game assets, ROMs and save files are excluded.

Thanks to DevilutionX, Team Mupung and Rodrigo Alfonso for gba-link-connection.
