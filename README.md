# AwesomeEpoch
<img width="999" height="698" alt="image" src="https://github.com/user-attachments/assets/a647942a-7773-45b8-bfc3-fa80ec2063c2" />

AwesomeEpoch adds modern quality-of-life features to the 32-bit World of Warcraft 3.3.5a client. Its DLL loads automatically under any Proton version or Wine through a `version.dll` proxy; no separate launcher is needed.

## Features
- **Stance & Form Dancing**: Change stance or form and cast another spell in the **same click**.
  - Put the stance line above the ability it enables. A macro that casts the ability first and swaps stance afterwards was written for the old two-click behaviour and will still take two clicks.
- **Modern Interaction Button**: Adds a modern client-style interaction button for smoother gameplay.
- **Action camera**: Adds ActionCam presets and command support, dynamic pitch, head movement, over-shoulder view, target-focused framing, smoothing, zoom spring, and collision recovery.
- **Camera API and events**: Adds `GetCameraZoom`, `GetCameraFOVDefaults`, `CenterCamera`, and player moving/looking/turning events.
- **Advanced nameplates**: Adds positioning and screen clamping, mouse interaction controls, freezing, occlusion/fading, and built-in cast-bar controls.
- **Cursor-Targeted Macros**: `[@cursor]` and `[@playerlocation]` place ground-targeted spells without the second click — `/cast [@cursor] Blizzard`.
- **See-Through-Walls Camera**: Retail-style camera collision fades obstructions instead of snap-zooming. Enable with `/console cameraIndirectVisibility 1`; set fade strength with `cameraIndirectAlpha` (0.6–1.0).
- **Miscellaneous APIs and controls**: Adds frame capture, extended interaction filtering/highlighting, longer tab-target range, projected-texture control, ground-target clamping, portrait resolution and object-highlight modes, plus configurable chat bubbles.
- **UI fixes**: Includes half-pixel correction, selectable texture sampling, pixel snapping, cooldown-swipe and cast-interruptible indicator fixes, and mouse-polling improvements.
- **World culling**: Adds the `worldCullMode` visibility-culling controls.
- **Unit and item APIs**: Adds `UnitIsSilenced`, `UnitIsDisarmed`, `UnitIsControlled`, `UnitOccupations`, `UnitOwner`, `UnitTokenFromGUID`, `GetSpellBaseCooldown`, and the upstream item/inventory API extensions.
- **MSDF vector fonts**: Crisp vector-based text rendering controlled by `MSDFMode` (`0` = off, `1` = on, `2` = on including unsafe fonts; default `0`) and `MSDFOutlinePass` (default `0`). Requires the included `skia.dll`.
- **Optional LuaJIT**: LuaJIT replacement is controlled by `luaSwap` and is off by default.
- **Included addons**: Addons.zip contains AwesomeEpochManager, Flash, AwesomeCVar, and DynamicCam.

## Installation on Linux (Proton/Wine)

Use the 32-bit Project Epoch 3.3.5a client (build 12342). Download and extract `AwesomeEpoch.zip`, then copy these files beside `Wow.exe`:

- `version.dll`
- `AwesomeWotlkLib.dll`
- `skia.dll`
- `Fonts_AwesomeWotLK/` (optional custom `.ttf`/`.otf` fonts; see its `README.txt`)

Extract `Addons.zip` into the client's `Interface/AddOns` directory. It contains AwesomeEpochManager, Flash, AwesomeCVar, and DynamicCam. WeakAuras is optional ([NoM0Re version](https://github.com/NoM0Re/WeakAuras-WotLK/archive/refs/heads/master.zip)).

Enable the native proxy with `WINEDLLOVERRIDES="version=n,b"`:

- **Steam**: Add `WINEDLLOVERRIDES="version=n,b" %command%` to the game's Launch Options.
- **Lutris**: In the game's configuration, add an environment variable named `WINEDLLOVERRIDES` with value `version=n,b`.
- **Heroic**: In the game's settings, add `WINEDLLOVERRIDES=version=n,b` under Environment Variables.
- **Bottles**: Add `WINEDLLOVERRIDES=version=n,b` to the bottle's environment variables.
- **Standalone Wine/Proton**: Run `WINEDLLOVERRIDES="version=n,b" wine Wow.exe` from the game directory.

Without this override, Wine uses its built-in `version.dll` and the client runs unmodified.

### Optional startup arguments

The DLL accepts the upstream client arguments `/character <name>`, `/realmlist <address>`,
`/realmname <name>`, `/login <account>`, and `/password <password>`. These are optional and
require no launcher. Avoid storing a password in persistent Lutris launch arguments because
process arguments may be visible to other users on the system.

LuaJIT remains opt-in: leave `luaSwap` at its default value `0` unless you specifically want to
replace the client's Lua VM.

## Build from source on Linux

On CachyOS/Arch Linux, install the build tools and xwin (CMake 3.28 or newer):

```bash
sudo pacman -S cmake ninja clang lld llvm
cargo install xwin
export PATH="$HOME/.cargo/bin:$PATH"
xwin --accept-license --arch x86 splat --output "$HOME/.local/share/xwin"
```

Then build the release DLLs:

```bash
scripts/build.sh Release
```

The output is in `build/Release/`. To build a debug configuration, run `scripts/build.sh Debug`. Set `XWIN_DIR` if the xwin SDK/CRT was installed somewhere other than `$HOME/.local/share/xwin`.

## Troubleshooting

- **The proxy is not loading**: Confirm `version.dll` is beside `Wow.exe` and that the launch environment includes `WINEDLLOVERRIDES="version=n,b"`. Run with `WINEDEBUG=+loaddll` and look for `version.dll` loaded as `native`.
- **The feature DLL does not load**: Keep `AwesomeWotlkLib.dll` and `skia.dll` beside `version.dll` and `Wow.exe`. All three files must be the 32-bit release builds.
- **Inspect startup logs**: `evasion_log.txt` is created beside `Wow.exe` on every launch and records native initialization and Lua registration diagnostics.
- **A custom font is missing**: Put supported `.ttf` or `.otf` files in `Fonts_AwesomeWotLK/` beside the DLLs.
- **Lua compatibility**: `luaSwap` defaults to `0`; do not enable it unless you want the optional LuaJIT VM replacement.

### Interaction Button for handheld console
<img width="930" height="102" alt="image" src="https://github.com/user-attachments/assets/cdd0fc44-e796-4891-a722-1f5f1932e25d" />

### AwesomeEpochManager Addon
<img width="365" height="503" alt="image" src="https://github.com/user-attachments/assets/db57b337-9bff-4bc7-b82a-b134e7c18ed6" />
<img width="1216" height="911" alt="image" src="https://github.com/user-attachments/assets/674fb2f8-3efb-47c7-81d9-6394d6338248" />

## Credits
AwesomeEpoch is built upon the **awesome_wotlk** project by **[someweirdhuman](https://github.com/someweirdhuman)**, **[NoM0Re](https://github.com/NoM0Re)** and **[FrostAtom](https://github.com/FrostAtom)**. Their work on [awesome_wotlk](https://github.com/someweirdhuman/awesome_wotlk) enables the modern CVar features that make this project possible. Thank you for your contributions to the WoW community!

## Other Mods I maintain
- [PlateCastBarFixed](https://github.com/thierbig/PlateCastBar-3.3.5-Fixed)
- [EpochAuthenticHD](https://github.com/thierbig/EpochAuthenticHD)
- [AddonList-Fixed](https://github.com/thierbig/AddonList-3.3.5-Fixed)
- [Auctionator-Fixed](https://github.com/thierbig/Auctionator-3.3.5-Fixed)
- [LossOfControlSmart](https://github.com/thierbig/LossOfControlSmart-3.3.5)
- [TrinketMenu](https://github.com/thierbig/TrinketMenu-3.3.5)

## Weakauras
- Feel free to use my other custom Epoch Weakauras: [https://wago.io/p/thierbig](https://wago.io/p/thierbig)

## License
The native project is licensed under the GNU GPL v3; the release archives include its license.
Bundled addons retain their own license notices.
