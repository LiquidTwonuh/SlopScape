# SlopScape

A third-person action RPG for Windows. Start in Copperhill on your own or bring a friend to hunt Greyfang on Mill Road.

**[Download for Windows x64](https://github.com/LiquidTwonuh/SlopScape/releases/latest/download/SlopScape-Windows-x64.zip)** · [All releases](https://github.com/LiquidTwonuh/SlopScape/releases) · [Report a bug](https://github.com/LiquidTwonuh/SlopScape/issues)

Extract the entire ZIP and open **SlopScape → MillRoad.exe**. MillRoad is the game's internal name. GitHub's green **Code** button downloads the source snapshot. The playable game is under **Releases**.

![A new traveler at the gate of Copperhill, with Mara by the wagon and Rook at the waystone](Preview/Copperhill.png)

## Play together

1. Use the **same build** on two Windows PCs on the same trusted private network.
2. On the first PC, choose **Host co-op**. Read the host's private IPv4 address on the HUD or pause screen.
3. On the second PC, choose **Join co-op**, enter that address and join. A host showing only `127.0.0.1` has no usable LAN address yet.
4. Aim at Greyfang and press the middle mouse button. Check that both players see the mark. Fight him together, then try leaving and rejoining as the guest.

This first hunt uses two temporary sword-and-shield characters. Both see Greyfang's health, 35 silver and two hides after a win. He returns after 14 seconds. Solo saves, quests and inventories stay separate.

Hosting uses TCP port 27261. There is no account, password, relay or matchmaking. Anyone who can reach the host on the LAN can fill the guest slot. Use a trusted network, keep the firewall enabled and don't forward the port. If Windows prompts when you host, limit access to the trusted private network.

## Start solo

Choose an empty slot to begin in simple travel clothes. Your training weapons cover all seven starting styles. Open **B** to change gear. Speak to Mara near the wagon for *The King's Share*, or find Rook by the waystone to take a Slayer contract.

| Action | Keyboard and mouse |
| --- | --- |
| Move, sprint, jump, dodge | WASD, Shift, Space, Ctrl |
| Attack, guard | Left mouse, right mouse |
| Ping, toggle target lock | Middle mouse, Shift + middle mouse |
| Skills | 1–9, 0 |
| Interact, journal, map | E, J, M |
| Gear, talents, character | B, T, C |

## Troubleshooting

- Extract all folders together. Keep the launcher beside the Engine and MillRoad folders.
- For a missing VCRUNTIME140 or MSVCP140 DLL, install the [Microsoft Visual C++ x64 runtime](https://aka.ms/vc14/vc_redist.x64.exe).
- For a connection issue, confirm both PCs use the same release and the host address belongs to the shared network. Guest Wi-Fi can isolate devices.
- When reporting a bug, include your release tag, whether you were the host or guest, and the last few steps. Leave private IP addresses and personal files out of public reports.

## What's in this repository

The Unreal Engine 5.6 runtime module, game target and release configuration are here for review. The source snapshot contains story and boss spoilers. It omits editor tools, uncooked content, third-party asset sources, saves and internal development history. The module alone cannot rebuild the complete game. Use the Windows download to play.

[Playtest terms and credits](PLAYTEST.txt) · [Changes](CHANGELOG.md)
