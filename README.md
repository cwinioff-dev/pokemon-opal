# Opal | Cinder Port

A standalone Game Boy Advance homebrew RPG. The first milestone covers a volcanic harbor and one wild route. All six creatures are original. No base game is required.

[Download the GBA ROM](https://github.com/cwinioff-dev/pokemon-opal/raw/refs/heads/main/Opal.gba)

![Starter selection](pick.png)
![Ash Reef encounter](battle.png)

## The Reef Bell update

On desktop mGBA the default controls are arrows to move, X for A, Z for B, Enter for Start and Backspace for Select. Press X on the highlighted starter and X again after the elder speaks. Press Enter twice in the field to save.

Press Start to check the optional Bell objective. Walk east along the safe path, then north to the blue stone. Bring the shell bell back to the elder in the white hat. In each subsequent reef encounter your first Tap raises mist that absorbs two points of incoming damage. The battle screen shows when it is available.

![Mist effect in battle](mist.png)

See [Design notes](DESIGN.md) for the three influences and next steps.

## Play

Save Opal.gba to Files, then import it in Delta on iPhone or open it with mGBA. This build is silent. Tested in the mGBA libretro core. On-device Delta testing is pending.

- Press Select on the title screen to set Nuzlocke for a new run. A continues an existing save. Start begins a new game and replacing a save requires confirmation.
- Choose Frondoe, Kilnkit or Brinray with left/right and A. B backs out.
- Walk east with the D-pad. Enter the tall grass above the path to find Coalclaw, Gloamfin or Budwing. A talks to the elder or reads the carved stone.
- Choose an elemental attack, Tap, Catch or Run with the D-pad and A. Tap deals four damage. Two taps take a fresh wild creature to half health, guaranteeing a catch if there is room. B highlights Run.
- Open the party with Start. Up/down and A change your lead. Press Start again to save or B to close. Stand immediately below the red clinic door and press A to heal.
- In Nuzlocke only the first wild encounter on Ash Reef is eligible, even if you run. Fainting is permanent and losing the last partner ends the run. Battle progress autosaves after every turn. Use the in-game save for continuity.

## Build and test

Use devkitARM with GBA startup files and gbafix on PATH. The release used devkitARM GCC 16.1, Python 3.12 and Pillow 13.0.0.

    python -m pip install Pillow==13.0.0
    python build.py
    python test.py path/to/mgba_libretro.dll

The test harness uses the mGBA libretro core matching your Python architecture. It runs simulated controller input, checks SRAM after reloading the ROM, and captures screens. Keep test outputs separate from personal saves.

The game runs in mode 3 at 240 by 160 pixels. The ROM is padded to 512 KiB. Two alternating checksummed records live in 32 KiB SRAM. The source graphics generator builds art.h locally. No emulator binaries or toolchains are bundled.
