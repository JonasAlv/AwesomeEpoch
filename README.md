# AwesomeEpoch
<img width="999" height="698" alt="image" src="https://github.com/user-attachments/assets/a647942a-7773-45b8-bfc3-fa80ec2063c2" />

AwesomeEpoch adds modern quality-of-life features to the 32-bit World of Warcraft 3.3.5a client. Its DLL loads automatically under any Proton version or Wine through a `version.dll` proxy; no separate launcher is needed.

## Features
- **Stance & Form Dancing**: Change stance or form and cast another spell in the **same click**.
  - Put the stance line above the ability it enables. A macro that casts the ability first and swaps stance afterwards was written for the old two-click behaviour and will still take two clicks.
- **Modern Interaction Button**: Adds a modern client-style interaction button for smoother gameplay.
- **Advanced Nameplates API**: Enables WeakAuras to anchor reactive spells such as Overpower and display castbars over enemy nameplates.
- **Cursor-Targeted Macros**: `[@cursor]` and `[@playerlocation]` place ground-targeted spells without the second click — `/cast [@cursor] Blizzard`.
- **See-Through-Walls Camera**: Retail-style camera collision fades obstructions instead of snap-zooming. Enable with `/console cameraIndirectVisibility 1`; set fade strength with `cameraIndirectAlpha` (0.6–1.0).
- **Unit Info API**: Adds `UnitIsSilenced`, `UnitIsDisarmed`, `UnitIsControlled`, `UnitOccupations`, `UnitOwner`, `UnitTokenFromGUID`, and `GetSpellBaseCooldown` for addons and WeakAuras.
- **MSDF Vector Fonts**: Crisp, vector-based text rendering controlled by `MSDFMode` (`0` = off, `1` = on, `2` = on including unsafe fonts). Requires the included `skia.dll`.
- **Additional QoL Features**: Various enhancements to improve gameplay.

## Installation on Linux (Proton/Wine)

Use the 32-bit WoW 3.3.5a client (build 12340). Download and extract `AwesomeEpoch.zip`, then copy these files beside `Wow.exe`:

- `version.dll`
- `AwesomeWotlkLib.dll`
- `skia.dll`
- `Fonts_AwesomeWotLK/` (optional custom `.ttf`/`.otf` fonts; see its `README.txt`)

Extract `Addons.zip` into the client's `Interface/AddOns` directory. It contains AwesomeEpochManager and Flash. PlateCastBarFixed is available [here](https://github.com/thierbig/PlateCastBar-3.3.5-Fixed/archive/refs/heads/main.zip); WeakAuras is optional ([NoM0Re version](https://github.com/NoM0Re/WeakAuras-WotLK/archive/refs/heads/master.zip)).

Enable the native proxy with `WINEDLLOVERRIDES="version=n,b"`:

- **Steam**: Add `WINEDLLOVERRIDES="version=n,b" %command%` to the game's Launch Options.
- **Lutris**: In the game's configuration, add an environment variable named `WINEDLLOVERRIDES` with value `version=n,b`.
- **Heroic**: In the game's settings, add `WINEDLLOVERRIDES=version=n,b` under Environment Variables.
- **Bottles**: Add `WINEDLLOVERRIDES=version=n,b` to the bottle's environment variables.
- **Standalone Wine/Proton**: Run `WINEDLLOVERRIDES="version=n,b" wine Wow.exe` from the game directory.

Without this override, Wine uses its built-in `version.dll` and the client runs unmodified.

## Build from source on Linux

On CachyOS/Arch Linux, install the build tools and xwin:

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
- **Inspect startup logs**: Set `AWESOME_VERBOSE=1` in the launch environment. The log is `%TEMP%\evasion_log.txt` in the active Wine/Proton prefix (typically `drive_c/users/<user>/Temp/evasion_log.txt`).
- **A custom font is missing**: Put supported `.ttf` or `.otf` files in `Fonts_AwesomeWotLK/` beside the DLLs.

### Interaction Button for handheld console
<img width="930" height="102" alt="image" src="https://github.com/user-attachments/assets/cdd0fc44-e796-4891-a722-1f5f1932e25d" />

### AwesomeEpochManager Addon
<img width="365" height="503" alt="image" src="https://github.com/user-attachments/assets/db57b337-9bff-4bc7-b82a-b134e7c18ed6" />
<img width="1216" height="911" alt="image" src="https://github.com/user-attachments/assets/674fb2f8-3efb-47c7-81d9-6394d6338248" />

### Enabling Castbars
To enable castbars over all enemy nameplates, install [PlateCastBarFixed](https://github.com/thierbig/PlateCastBar-3.3.5-Fixed/archive/refs/heads/main.zip).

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
This project is licensed under the MIT License.
