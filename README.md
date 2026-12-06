# Doom Chosen

**Classic Doom with online lobbies through a server of its own (no port forwarding), bots and a live
game dashboard**: the idea of [NotBlood Chosen](https://github.com/AdrianPol-projects/NotBlood-Chosen),
Duke3D Chosen and Half-Life Chosen, for Doom.

It is [Woof!](https://github.com/fabiangreffrath/woof) (`README-Woof.md`), a Boom/MBF21 source port that
plays **The Ultimate Doom, Doom II, Final Doom (TNT: Evilution, The Plutonia Experiment), Freedoom,
Chex Quest, Hacx, Rekkr** and the PWADs made for them (vanilla, limit-removing, Boom, MBF, MBF21,
UMAPINFO, DEHACKED), with Woof!'s own multiplayer menu and network code, plus:

- **Online lobbies**: Options > Multiplayer. *Create Game* with **Online Lobby** on opens a lobby on
  the relay server; friends pick it in *Join Game > Find Online Lobbies* (or the **Online** tab). The
  game's UDP traffic goes through the relay, so nobody forwards ports. The public server is
  **doom.pi-mole.com** (also a live view of the games in the browser); any
  [NotBlood Chosen relay](https://github.com/AdrianPol-projects/NotBlood-Chosen/blob/main/SERVER.md)
  works (**Online** tab: *Server*, *Key*; *Lobby Password* for a private lobby).
- **Bots**: *Bots* and *Bot Skill* in *Create Game* fill the free player slots (Doom has 4). Start a
  game alone with bots for a deathmatch or co-op game with them; in a network game the bots play on
  every machine alike (they are computed from the game state, so they stay in sync, also with Woof!'s
  rollback netcode). They fight with the weapon that suits the distance, strafe, pick up items, open
  doors, follow you in co-op and come back after dying.
- **Match types** (*Match* in *Create Game*, deathmatch games): **Gun Game** (every kill gives the next weapon,
  pistol to fist; a fist kill wins) and **Last Man Standing** (3 lives each; who is out stays down; the last one
  left wins the round). They are worked out from the players' frags, so every machine and every rollback agrees.
- **Co-op saves**: saving in a network game saves on every player's machine at the same moment (Woof!'s
  network saves); *Continue* in *Create Game* starts the network game from that save slot on every machine.
- **Live dashboard**: the host sends players, health, armor, frags and positions to the relay's page.

You need the game files: `DOOM.WAD`, `DOOM2.WAD`, `TNT.WAD`, `PLUTONIA.WAD` (Steam, GOG, the CD), or
the free `freedoom1.wad` / `freedoom2.wad`. Everybody in a lobby needs the same IWAD and Doom Chosen
version; lobbies only list Doom Chosen games of the same game.

> **Status: test builds** (Windows x64 for now) from
> `.github/workflows/build.yml`; versions are on [Releases](https://github.com/AdrianPol-projects/Doom-Chosen/releases).
> The lobby code is tested against a real relay (`src/chosen/test/run_test.sh`), Woof!'s demo tests
> run on every build, the bots are only compiled: nobody has played them yet.

## Public online lobbies

Anybody can play online, with no account, no key and no port forwarding: the public server
**[doom.pi-mole.com](https://doom.pi-mole.com/)** keeps a list of lobbies that everyone sees and can join. Desktop and browser players play
together (everybody needs the same version).

- **Host a lobby:** Options › Multiplayer › **Create Game** with *Online Lobby* on (bots, match type and *Join During Game* are there too). In a web browser: open **https://doom.pi-mole.com/play/**, pick your game files once
  (they stay in the browser), then host the same way.
- **Join a lobby:** Options › Multiplayer › Join Game › **Find Online Lobbies**, then pick a lobby. Or open **https://doom.pi-mole.com/**, the live page with every lobby, and click
  **Join in browser** under one: the game starts in the browser and goes straight into that lobby.
- **Lobby settings** (the host):
  - **Password** (optional): makes the lobby private: only players who type the same password get in.
  - **Join during game:** *anybody* can join the running game, *the host lets them in* (each player waits until
    you answer: Multiplayer › Online › *Let Waiting Player In* / *Turn Waiting Player Away*), or *locked* (nobody new gets in).
- **Limits:** the server is a small Raspberry Pi, so it runs at most **4 public lobbies of this game at once**
  (and a limited number of players). When they are all taken, a new lobby says the server is busy: try again later.
  Whoever has the server's **key** (Multiplayer › Online › *Key*) can always host and connect, even when the public slots are full.
  On the server's page the small **Key** button at the top takes the key: the page then also lists the priority
  lobbies (hosted with the key), and the browser game started from that page uses the key too.


## Files

| | |
| --- | --- |
| `src/chosen/` | the relay client and lobby logic shared by the Chosen ports (MIT, `src/chosen/LICENSE`) |
| `src/ch_online.c` | the lobbies in Woof!'s Multiplayer menu, dashboard stats |
| `src/ch_bot.c` | the bots; hooked into `G_Ticker` (`g_game.c`), the game settings (`nw_defs.h`, `nw_structrw.c`, `d_net.c`) and the rollback prediction (`d_rollback.c`) |

## Next

1. Play it: an online game with bots between two machines.
2. Android (Woof! has no Android build yet: SDL3 app project and touch controls).
3. Bots: lifts, keys and switches on purpose (they now only press use at walls), more than 4 players.

## Licenses

Woof! and the rest of the engine: GPL 2 (`COPYING`). Doom Chosen's own files (`src/chosen/`,
`src/ch_bot.*`, `src/ch_online.*`): MIT. No game data is included. Doom is a trademark of id Software;
this project isn't made or endorsed by id Software.

Credits: Woof! by Fabian Greffrath, Roman Fomin and contributors (based on WinMBF, Boom, MBF, Chocolate
Doom and PrBoom+), Doom by id Software.
