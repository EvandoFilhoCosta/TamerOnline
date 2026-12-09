# Playing with friends: the server on Ubuntu or on this PC (2026-10-21)

The owner wants a weekend test with friends: a game server on the Ubuntu machine `<IP_DO_SERVIDOR>` and a Windows game
for each friend, who logs in through the backend as today.

## What the investigation found
1. **The Launcher engine cannot build a dedicated server, for Linux or for Windows.** `Engine\Binaries\Linux` has no
   game or server libraries (the Linux target platform is not installed), and a Server target needs an engine compiled
   from source. Checked in the engine: `IsRunningDedicatedServer()` (`Core/Public/Misc/CoreMisc.h`) is always false in
   a Game build, so a packaged *game* never runs as a dedicated server, whatever the command line says.
2. **A Linux game package as a headless listen host** would need the Linux target platform in the Launcher (Options →
   Target Platforms → Linux) and the toolchain, and it would still carry a local player of its own (the host's empty
   trainer in the world, the login screen running headless). The project is built for a dedicated server (ADR-003);
   this path is not used.
3. **The toolchain** UE 5.8 asks for (`Engine/Config/Linux/Linux_SDK.json`): `v26_clang-20.1.8-rockylinux8`, from
   Epic's "Linux Development Requirements" page; it sets `LINUX_MULTIARCH_ROOT`. Not installed on this PC.
4. **How a friend reaches the server:** the server registers itself in the backend with `DevServerHost:port`
   (`UPTServerBackendSubsystem::ServerStarted`); the game's Play asks the backend and travels there. So the server is
   started with its public address and the game package names no server. No secret is involved: the server's
   development secret is made on its own machine (`Saved/PTOnline/DevServerSecret.txt`).

## Path A, this weekend: this PC is the server (works today)
1. The router (or Windows firewall): open **UDP 7777** to this PC. Find the public address (e.g. a "what is my ip" site).
2. `Tools\dev\Start-DevServer.bat /Game/TamerOnline/Maps/L_Starter 7777 <public address>` (the third argument makes it
   register that address and gives nobody the GOD role). Leave the window open.
3. The friends' game: `powershell -ExecutionPolicy Bypass -File Tools\dev\Package-Windows.ps1` (30 to 90 minutes the
   first time), zip `Saved\Builds\Windows\Windows` and send it. They open `TamerOnline.exe`, log in, Play.
4. Stop: close the server window.

## Path B, the Ubuntu machine (M10 work, needs a source engine)
What the owner installs once, on this PC:
1. Link the Epic account to GitHub (epicgames.com → Apps and accounts → GitHub), accept the invite, clone
   `EpicGames/UnrealEngine` branch `5.8` to a disk with ~250 GB free (e.g. `D:\UnrealEngine`), run `Setup.bat`, then
   `GenerateProjectFiles.bat`. Building the engine takes 1 to 3 hours.
2. The Linux toolchain `v26_clang-20.1.8-rockylinux8` (installer from Epic's page); check `LINUX_MULTIARCH_ROOT`.
3. `powershell -ExecutionPolicy Bypass -File Tools\dev\Package-LinuxServer.ps1 -Engine D:\UnrealEngine`
   (`Source/TamerOnlineServer.Target.cs` is the server target; the first run builds the engine's Linux server modules).
4. Copy `Saved\Builds\LinuxServer\LinuxServer` to the Ubuntu machine (e.g. `scp -r`).

On the Ubuntu machine:
1. Nothing else to install for the server itself (it carries its own libraries). A user without root is enough.
2. The cloud's security group and `ufw` (if on): allow **UDP 7777** inbound (`sudo ufw allow 7777/udp`).
3. Start: `./start-server.sh <IP_DO_SERVIDOR>` (optional map and port after it). To keep it running after logout:
   `tmux new -s tameronline`, start it inside, then Ctrl+B D; back with `tmux attach -t tameronline`.
4. Stop: Ctrl+C in its window (or `tmux kill-session -t tameronline`).

Friends use the same Windows package as path A (it names no server).

## Notes
- Local-only assets (the bought packs, `Content/_LocalWorld01`, creature models) end up inside a local package; the
  package is a build output in `Saved\Builds` and is never committed. Sending it to friends is the owner's call.
- A server registered with a public address takes logins from anyone with the game and an account on the backend.
- `bRequireTicket` is off in development: a friend who travels by address without a ticket plays unsaved.
