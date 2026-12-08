# Dynamic AutoDeafen

Automatically deafens you on Discord after reaching a configurable percentage in Geometry Dash, then undeafens you when you die, finish, restart or leave the level.

Unlike traditional AutoDeafen mods, Dynamic AutoDeafen can calculate the deafen threshold relative to your StartPos, making it especially useful for practicing difficult levels.

Configure the mod directly from its icon in the pause menu. Disabled by default.

### Features

- Automatic StartPos detection and relative deafen thresholds.
- Separate percentage settings for normal runs and StartPos runs.
- Automatic undeafen when an attempt ends.
- Quick access to settings through a circular pause menu button.
- Customizable Discord keybind, including Pause/Break options.
- Optional Practice Mode support.
- Keyboard input handled by a low-priority worker thread to avoid blocking gameplay.

### How it works

Set **Normal Deafen %** to 70% and **StartPos Offset %** to 10%, for example:

| Starting percentage | Deafen at |
| --- | --- |
| 0% | 70% |
| 20% | 30% |
| 50% | 60% |
| 85% | 95% |

The threshold is recalculated automatically for each attempt. If it exceeds 100%, no deafen is triggered.

### Setup

1. Open Discord's User Settings > Keybinds and configure a **Toggle Deafen** shortcut.
2. Open Dynamic AutoDeafen's settings in Geode or through the pause menu.
3. Enable the mod and select the same physical key or key combination.
4. Configure your normal and StartPos percentages.

Start your runs with Discord undeafened. Disable other AutoDeafen mods to prevent conflicts.

**Tip:** To disable Discord's deafen sound, look for the Deafen sound option in Discord's notification or sound settings.

### Before reporting an issue

- Make sure you are using the latest version of the mod.
- Check that the mod is enabled and that your Discord keybind matches.
- If you use Pause/Break, try the dedicated Pause/Break options.
- Disable the hotkey test setting after troubleshooting.
- Remember that the mod simulates a keyboard shortcut; it does not read Discord's actual deafen state.
- The current build targets Windows x64, Geometry Dash 2.2091 and Geode 6.1.0. Platformer mode is not supported.

Found a bug or have a suggestion? Feel free to open an [issue](https://github.com/Xorkox/Dynamic-Deafen/issues). Include your mod version, settings and relevant Geode logs when reporting a bug.

### Installation

Download the Windows build from [GitHub Actions](https://github.com/Xorkox/Dynamic-Deafen/actions), extract the artifact, place the `.geode` file in your Geometry Dash `geode/mods` folder, and restart the game.
