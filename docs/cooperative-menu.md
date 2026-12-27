# Co-op from the Call of Pripyat main menu

> This document describes the **legacy overlay** Host/Join path. It does not establish a working native authoritative campaign over LAN. The current managed developer path still verifies a shared local package and uses loopback. Full remote campaign joining (verified package transfer, durable member enrollment, and the actual native role acknowledgement) remains a separate requirement; no separate multi-copy launcher is part of the planned player experience.

The overlay DLL adds **Cooperative** (**Кооператив**) as a native entry in the original root menu. No console command, PowerShell script or replacement retail UI files are needed.

1. Launch the same OXRMP build from both separate game copies. One PC: leave the address at **127.0.0.1** on both. For two PCs on a trusted LAN enter the host PC's own private IPv4 address on **both**. Use the same UDP port (default **29860**).
2. Open **Cooperative**, choose **Host** on the first instance and **Join** on the second. Return with **Back** and resume, start or load the same level in both instances. Host and guest may choose their roles before loading. The endpoint starts only with a ready local actor in a single-player level. Selecting a role is not a successful handshake; the menu shows the actual last transport state.
3. Reopen the menu to inspect status or correct the address. Reapply **Join** after a level/build mismatch; a busy port or unreachable host is retried. **Single player** disconnects and disables the transport in this process. **Back** alone discards edits that have not been applied.
4. Mouse or keyboard: use the original menu navigation to open the entry. In the dialog Tab switches between fields, F1 hosts, F2 joins, F3 returns to solo, Esc goes back. Changes are per process; no user configuration is written.

Keep both game windows out of the pause menu during the actual session. Use separate writable profiles/saves for two copies on one PC. The menu uses the same manifest as the default Windows playtest script, `cop-local-test`. If you use custom launcher arguments, they stay active until a role is explicitly chosen in the menu. A normal solo launch opens no co-op sockets. Private LAN/loopback only: no lobby service, public address or port forwarding; this transport is intended only for trusted peers.
