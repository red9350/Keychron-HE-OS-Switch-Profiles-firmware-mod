# Keychron HE: Mac/Win switch selects the gamepad profile and controller recognition

A firmware mod for **Keychron HE boards** and
[Keychron's QMK firmware](https://github.com/Keychron/qmk_firmware).

When you flip the Mac/Win switch:

| Switch moved to | FN held | FN not held |
|---|---|---|
| **Mac** | Mac layer **and** the gamepad profile (Profile 3 by default) | Mac layer only, profile unchanged |
| **Win** | Windows layer **and** the default profile (Profile 1 by default) | Windows layer only, profile unchanged |

The layer change is always done by Keychron's own firmware, with or without FN. This
add-on never touches layers: it only adds the profile change on top, when FN is held.

Holding FN can be made optional with `OSPROF_REQUIRE_FN` (see Settings).

It also manages the keyboard's **controller recognition**, the XInput (Xbox controller)
mode that can be turned on and off in Keychron Launcher:

| What you do | Controller recognition |
|---|---|
| Flip the switch to **Mac** (FN or not) | turned **on** |
| Flip the switch to **Win** (FN or not) | turned **off** |
| Select the **gamepad profile** by hand (`Fn + P` + number, or Launcher) | turned **on** |
| Select **any other profile** by hand | turned **off** |

The most recent action decides. For example, on Win you can select the gamepad profile
with the shortcut and controller recognition comes on, until you next flip the switch or
select another profile. Whenever it changes, the keyboard restarts itself for a moment so
the computer sees the change (see "No unplugging needed" below).

Nothing is applied when the keyboard starts: it keeps the profile and the controller
setting it had when it was last used.

It uses Keychron's own `profile_select()`, the same function the Fn + P profile keys
use, so the choice is saved and shown in Keychron Launcher as if you had picked it by
hand.

> Community project, not affiliated with or endorsed by Keychron or the QMK
> project. Flashing custom firmware is at your own risk. You can always go back
> to the stock firmware (see [Going back to stock](#going-back-to-stock)).

> Jump to [Build and flash](#build-and-flash) for compilation instructions.

## Good to know

- **Which setting it controls.** It switches the XInput bit of the keyboard's game
  controller mode, which I take to be the controller option you see in Launcher (it
  is the one Keychron's support article calls "Xinput" / the Xbox button). Other bits
  of that mode, such as typing while in gamepad mode, are left as they are.
- **A generic gamepad can remain.** This firmware is built with both an XInput
  controller and a generic HID joystick. Turning XInput off removes the Xbox
  controller, but the keyboard can still show up as a generic game controller on
  your computer. This add-on can't remove that one.
- **No unplugging needed.** Launcher warns that after turning XInput off you must
  unplug the cable to turn it back on. From reading Keychron's code, the reason is that
  the firmware edits the USB descriptors in memory when XInput is off and never undoes
  the edit, so only a restart of the keyboard brings it back. Reconnecting USB in
  software isn't enough. So when this add-on changes the setting over the USB cable, it
  restarts the keyboard for you (about a second, it comes back on its own), with
  everything saved first. That restart is the same as a replug as far as XInput is
  concerned. This is controlled by `OSPROF_REBOOT_ON_CONTROLLER_CHANGE`. There is no
  restart over Bluetooth or 2.4 GHz, and nothing changes or restarts at start-up, so it
  can't get stuck in a restart loop. If you change something while the keyboard is on
  wireless and the change doesn't show up once you plug in the cable, unplug and replug
  once.
- **Windows can remember.** Windows can remember an Xbox controller from earlier, and
  Keychron's support article describes a registry cleanup for that.
- **It changes the keyboard's saved settings.** The new state is saved on the
  keyboard like a change made in Launcher, so it persists after power-off. If you
  edit your profiles in Launcher, set the profile numbers below to match.


## Requirements

- A Keychron keyboard (this guide is for the **K10 HE** (ANSI or ISO)).
- A computer with Python 3 and Git, to build the firmware.
- Roughly 10 minutes and a USB cable. The wireless dongle doesn't need to be
  flashed, only the keyboard.
  
  
## Settings

The settings are the `#define` lines in the `SETTINGS` block near the top of
`os_switch_profile.c`. Each is already set to its default, with the default written in
a comment above it. Edit the value, then compile and flash again. Profiles are numbered
from 0: 0 is "Profile 1" in Launcher, 1 is "Profile 2", 2 is "Profile 3".

| Setting | Default | Allowed | What it does |
|---|---|---|---|
| `OSPROF_MAC_PROFILE` | `2` | 0 to 2 | Profile used while the switch is on Mac. |
| `OSPROF_WIN_PROFILE` | `0` | 0 to 2 | Profile used while the switch is on Win. |
| `OSPROF_REQUIRE_FN` | `true` | `true` or `false` | `true`: the profile only changes when FN is held while flipping the switch. `false`: it changes on every flip. |
| `OSPROF_CONTROLLER_OFF_NOT_MAC` | `true` | `true` or `false` | Turn controller recognition (XInput) off while the switch is not on Mac. |
| `OSPROF_CONTROLLER_ON_MAC` | `true` | `true` or `false` | Turn it back on while the switch is on Mac. With `false`, Mac mode never turns it on, so after it has been turned off you must turn it on again in Launcher. Only used if the setting above is `true`. |
| `OSPROF_CONTROLLER_FOLLOWS_PROFILE` | `true` | `true` or `false` | When you change the profile by hand (`Fn + P` + number, or Launcher), turn controller recognition on for the gamepad profile (`OSPROF_MAC_PROFILE`) and off for every other profile. `false`: manual profile changes never touch it. Profile changes made by the switch don't count as manual. |
| `OSPROF_REBOOT_ON_CONTROLLER_CHANGE` | `true` | `true` or `false` | After controller recognition is changed (by the switch or by a manual profile change), restart the keyboard (about a second) so the computer sees the change and XInput can be turned back on without unplugging the cable. With `false` the change is saved but only reaches the computer after you replug the cable. Only used over the USB cable; never at start-up. |
| `OSPROF_SHOW_INDICATION` | `true` | `true` or `false` | Show Keychron's profile indication (the number keys light up briefly) when the profile changes. Nothing is shown at power-on either way. |

For example, to have Mac mode select Profile 2 on every flip, silently:

```c
#define OSPROF_MAC_PROFILE 1
#define OSPROF_REQUIRE_FN false
#define OSPROF_SHOW_INDICATION false
```

To only ever turn controller recognition **off** (never back on):

```c
#define OSPROF_CONTROLLER_ON_MAC false
```

Out-of-range values stop the build with an error that names the setting.


## How it works

- **The switch.** Keychron's firmware already uses the usual Mac/Win callback,
  `dip_switch_update_user()`, for factory testing, so this add-on uses the mask version,
  `dip_switch_update_mask_user()`, which nothing else defines. QMK calls it whenever the
  switch changes, and once at start-up; that start-up call only reports the switch's
  position, it isn't a flip, and it is ignored. Bit 0 is the Mac/Win switch (set = Mac).
  The Mac/Windows layer itself has already been changed by Keychron's code before this
  runs.
- **"FN held".** It is detected by QMK's `layer_state` being non-zero, which is the case
  while a momentary layer key such as FN is held. Any other layer that is switched on
  would count too; Keychron's stock keymap has none.
- **Manual profile changes.** `housekeeping_task_user()` runs on every pass of the
  keyboard's main loop and compares the current profile number with the one it saw last
  (a single byte comparison). A difference that this add-on didn't cause itself is a
  manual change, whether it came from the shortcuts, a profile key or Launcher.
- **Controller recognition** is changed with Keychron's own `game_controller_mode_set()`
  (the same call Launcher uses), which does nothing if the value is already right. The
  keyboard is restarted with QMK's `soft_reset_keyboard()` so the computer sees the new
  USB descriptors.
- Selecting a profile only writes to the keyboard's memory when the profile actually
  changes.


## Build and flash

These steps use Keychron's official QMK fork. The board is defined in
`keyboards/keychron/k10_he/`, with `ansi` and `iso` variants.

### 1. Install the QMK CLI and get the firmware source

```bash
python3 -m pip install qmk
qmk setup Keychron/qmk_firmware
```

This clones Keychron's repository to `~/qmk_firmware` and installs the build
tools. Answer `y` when it asks to install missing dependencies. On Windows, use
the [QMK MSYS](https://msys.qmk.fm/) environment and run the same commands in
it.

### 2. Add the keymap

Use `ansi` or `iso` to match your keyboard. The examples below are for ANSI.

```bash
cd ~/qmk_firmware/keyboards/keychron/k10_he/ansi/keymaps

# start from Keychron's stock keymap
cp -r keychron gamepadswitch

# copy ALL the files from this repository into it
cp /path/to/os_switch_profile gamepadswitch/
```

To combine it with my other firmware mods ([Lock light](https://github.com/red9350/Keychron-Lock-Indicator-firmware-mod) and [HE Calibration guard](https://github.com/red9350/Keychron-HE-Calibration-Guard-firmware-mod)), put all the `.c` files in
one keymap folder and list them in a single `rules.mk` containing:

```make
VIA_ENABLE = yes
SRC += calibration_guard.c lock_indicator.c os_switch_profile.c
```

### 3. Compile

```bash
cd ~/qmk_firmware
qmk compile -kb keychron/k10_he/ansi -km gamepadswitch
```

For the ISO model, use `keychron/k10_he/iso` (and put the keymap folder under
`.../k10_he/iso/keymaps/` in step 2).

A successful build ends with a line like
`Creating binary load file for flashing: ... keychron_k10_he_ansi_gamepadswitch.bin`,
and the finished file is saved in the `qmk_firmware` folder as
`keychron_k10_he_ansi_gamepadswitch.bin`.

### 4. Flash

Put the keyboard into bootloader mode (from Keychron's instructions for this
board):

1. Disconnect the USB cable.
2. Set the mode switch to **Cable**.
3. Hold down the **Esc** key (or press the reset button underneath the space
   bar) and keep it held.
4. Plug the USB cable back in.

Then either let QMK flash it:

```bash
qmk flash -kb keychron/k10_he/ansi -km gamepadswitch
```

or open `keychron_k10_he_ansi_gamepadswitch.bin` in
[QMK Toolbox](https://github.com/qmk/qmk_toolbox) and press **Flash**. The
keyboard restarts on its own when it's done.

Flashing can reset settings stored on the keyboard, so check your lighting and
key remaps in [Keychron Launcher](https://launcher.keychron.com/) afterwards.


### Going back to stock

Flash Keychron's official firmware the same way (QMK Toolbox, or Keychron's
firmware page), or compile the unmodified keymap:

```bash
cd ~/qmk_firmware
git checkout keyboards/keychron/k10_he/
qmk compile -kb keychron/k10_he/ansi -km keychron
```
