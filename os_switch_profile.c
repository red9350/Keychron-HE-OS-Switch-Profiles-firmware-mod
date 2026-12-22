/* Mac/Win switch -> analog profile, for the Keychron K10 HE
 * ==========================================================
 *
 * What happens when you flip the Mac/Win switch:
 *
 *   FN held, to Mac:  Mac layer (default layer 0)  AND the gamepad profile
 *   FN held, to Win:  Windows layer                AND the default profile
 *   FN not held:      the layer changes as usual, the profile is left alone
 *
 * The layer change is always done by Keychron's own firmware, whether FN is held
 * or not; this add-on never touches layers. It only adds the profile change on
 * top, when FN is held. (Holding FN can be made optional, see OSPROF_REQUIRE_FN.)
 *
 * It also controls the keyboard's controller recognition (the XInput / Xbox
 * controller mode that you can turn on and off in Keychron Launcher): it is
 * turned OFF whenever the switch is not on Mac, and turned back ON when the
 * switch goes to Mac. This follows the switch position alone, no FN needed.
 *
 * It also follows manual profile changes: when you select a profile yourself, with
 * the Fn + P + number shortcuts (or in Keychron Launcher), controller recognition
 * is turned ON if you selected the gamepad profile and OFF for any other profile.
 * The most recent of the two (a flip of the switch or a manual profile change)
 * decides. See the OSPROF_CONTROLLER_* settings.
 *
 * Nothing is applied when the keyboard starts: it keeps the profile and the
 * controller setting it had when it was last used.
 *
 * Why the keyboard reboots: the computer reads this setting from the keyboard's
 * USB descriptors, and Keychron's firmware edits those in memory without ever
 * undoing the edit, so turning XInput back on only works after the keyboard has
 * restarted. That is why Launcher tells you to unplug the cable. This add-on
 * restarts the keyboard for you right after the setting changes (it takes about
 * a second and comes back on its own), so you never need to unplug anything. See
 * OSPROF_REBOOT_ON_CONTROLLER_CHANGE.
 *
 * It uses Keychron's own profile_select(), the same function the Fn + P profile
 * keys use, so the choice is saved and shown in Keychron Launcher exactly as if
 * you had selected it by hand.
 *
 * SETTINGS
 * --------
 * Edit the values in the SETTINGS block below, then compile and flash again.
 * Profiles are numbered from 0, so profile 0 is "Profile 1" in Keychron Launcher,
 * 1 is "Profile 2" and 2 is "Profile 3".
 *
 * OSPROF_MAC_PROFILE      Profile used while the switch is on Mac.
 *   Example:  set to 1 and Mac mode selects Profile 2 instead of Profile 3.
 *
 * OSPROF_WIN_PROFILE      Profile used while the switch is on Win.
 *   Example:  set to 1 and Win mode selects Profile 2 instead of Profile 1.
 *
 * OSPROF_REQUIRE_FN       true = the profile only changes when FN is held while
 *   you flip the switch. false = it changes on every flip, FN or not.
 *   Example:  set to false and every flip selects the matching profile.
 *
 * OSPROF_CONTROLLER_OFF_NOT_MAC  true = controller recognition (XInput) is
 *   turned off while the switch is not on Mac. false = this add-on never turns
 *   it off.
 *   Example:  set to false and flipping to Win leaves controller recognition as
 *   it is.
 *
 * OSPROF_CONTROLLER_ON_MAC  true = controller recognition (XInput) is turned
 *   back on while the switch is on Mac, so it works again after having been
 *   turned off on Win. false = Mac mode leaves it as it is, so once it has been
 *   turned off you have to turn it on again yourself in Keychron Launcher.
 *   Only has an effect if OSPROF_CONTROLLER_OFF_NOT_MAC is true.
 *   Example:  set to false and Mac mode never turns controller recognition on.
 *
 * OSPROF_CONTROLLER_FOLLOWS_PROFILE  true = when you change the profile by hand
 *   (the Fn + P + number shortcuts, or Keychron Launcher), controller recognition
 *   is turned ON if the selected profile is OSPROF_MAC_PROFILE (the gamepad
 *   profile) and OFF for every other profile. Changes made by flipping the switch
 *   are not counted as manual, the switch rules above handle those. false = a
 *   manual profile change never touches controller recognition.
 *   Example:  set to false and choosing profiles with the shortcuts only changes
 *   the profile.
 *
 * OSPROF_REBOOT_ON_CONTROLLER_CHANGE  true = after controller recognition is
 *   changed (by the switch or by a manual profile change), the keyboard restarts
 *   itself (about a
 *   second), so the computer sees the change and XInput can be turned back on
 *   without unplugging the cable. Everything is saved before it restarts. false
 *   = no restart: the change is saved, but it only reaches the computer after
 *   you unplug and replug the cable. Only used while the keyboard is connected
 *   by USB cable; over Bluetooth or 2.4 GHz nothing is restarted. Nothing is
 *   changed or restarted when the keyboard starts, so it can never get stuck in a
 *   restart loop.
 *   Example:  set to false if you don't want the keyboard to restart.
 *
 * OSPROF_SHOW_INDICATION  true = Keychron's profile indication is shown when
 *   the profile is changed by flipping the switch (the number keys of the
 *   selected profile light up for a moment, and the lighting is switched on for
 *   that moment if it was off). false = change silently.
 *   Example:  set to false for no lighting change when the profile changes.
 */
#include QMK_KEYBOARD_H
#include "profile.h"
#include "game_controller_common.h"
#include "transport.h"  // get_transport()

/* ===================== SETTINGS: edit the values here ===================== */

// Default: 2 (Profile 3, Keychron's gamepad profile). Profile used on Mac (0-2).
#define OSPROF_MAC_PROFILE 2

// Default: 0 (Profile 1). Profile used on Win (0-2).
#define OSPROF_WIN_PROFILE 0

// Default: true. true = the profile only changes when FN is held while flipping
// the switch (a flip without FN only changes layer). false = every flip changes it.
#define OSPROF_REQUIRE_FN true

// Default: true. Turn controller recognition (XInput) off while the switch is
// not on Mac.
#define OSPROF_CONTROLLER_OFF_NOT_MAC true

// Default: true. Turn controller recognition (XInput) back on while the switch is
// on Mac. Only used if OSPROF_CONTROLLER_OFF_NOT_MAC is true.
#define OSPROF_CONTROLLER_ON_MAC true

// Default: true. When you change the profile by hand (Fn + P + number, or
// Launcher), turn controller recognition on for the gamepad profile
// (OSPROF_MAC_PROFILE) and off for every other profile.
#define OSPROF_CONTROLLER_FOLLOWS_PROFILE true

// Default: true. Restart the keyboard (about a second) after controller
// recognition changes, so the computer sees it and XInput can be turned back on
// without unplugging the cable. false = the change only reaches the computer
// after you replug the cable.
#define OSPROF_REBOOT_ON_CONTROLLER_CHANGE true

// Default: true. Show Keychron's profile indication when the profile changes.
#define OSPROF_SHOW_INDICATION true

/* ========================== end of settings =============================== */

_Static_assert(OSPROF_MAC_PROFILE >= 0 && OSPROF_MAC_PROFILE < PROFILE_COUNT, "OSPROF_MAC_PROFILE must be a valid profile number");
_Static_assert(OSPROF_WIN_PROFILE >= 0 && OSPROF_WIN_PROFILE < PROFILE_COUNT, "OSPROF_WIN_PROFILE must be a valid profile number");
_Static_assert(OSPROF_REQUIRE_FN == true || OSPROF_REQUIRE_FN == false, "OSPROF_REQUIRE_FN must be true or false");
_Static_assert(OSPROF_CONTROLLER_OFF_NOT_MAC == true || OSPROF_CONTROLLER_OFF_NOT_MAC == false, "OSPROF_CONTROLLER_OFF_NOT_MAC must be true or false");
_Static_assert(OSPROF_CONTROLLER_ON_MAC == true || OSPROF_CONTROLLER_ON_MAC == false, "OSPROF_CONTROLLER_ON_MAC must be true or false");
_Static_assert(OSPROF_CONTROLLER_FOLLOWS_PROFILE == true || OSPROF_CONTROLLER_FOLLOWS_PROFILE == false, "OSPROF_CONTROLLER_FOLLOWS_PROFILE must be true or false");
_Static_assert(OSPROF_REBOOT_ON_CONTROLLER_CHANGE == true || OSPROF_REBOOT_ON_CONTROLLER_CHANGE == false, "OSPROF_REBOOT_ON_CONTROLLER_CHANGE must be true or false");
_Static_assert(OSPROF_SHOW_INDICATION == true || OSPROF_SHOW_INDICATION == false, "OSPROF_SHOW_INDICATION must be true or false");

// Turn controller recognition (the XInput bit of Keychron's game controller mode)
// on or off, leaving the other bits of that mode untouched. The mode is saved by
// Keychron's own game_controller_mode_set(), which does nothing if it is already
// what we want. Returns true if the setting really changed.
static bool osprof_set_controller_recognition(bool on) {
    uint8_t mode[2] = {0};
    game_controller_mode_get(mode); // the current mode is returned in mode[1]

    uint8_t wanted = on ? (mode[1] | GC_MASK_XINPUT) : (mode[1] & (uint8_t)~GC_MASK_XINPUT);

    return game_controller_mode_set(wanted);
}

// Restart the keyboard so the computer sees a new controller setting (see the top
// of this file). Everything is already saved by then. Only over the USB cable,
// where it matters.
static void osprof_reboot_if_needed(bool controller_changed) {
    if (controller_changed && OSPROF_REBOOT_ON_CONTROLLER_CHANGE && get_transport() == TRANSPORT_USB) {
        soft_reset_keyboard();
    }
}

// The profile the housekeeping task below last saw (0xFF = not read yet). The
// switch code updates it too, so that profile changes made by the switch are not
// mistaken for manual ones.
static uint8_t osprof_last_profile = 0xFF;

// QMK calls this whenever the Mac/Win switch changes, and once at start-up with
// the switch's current position (that first call is not a flip, and does nothing).
// Keychron already uses dip_switch_update_user() for something else, so we use the
// mask version, which nothing else defines. Bit 0 of the mask is the Mac/Win
// switch: set = Mac, which is default layer 0 in Keychron's keymap.
bool dip_switch_update_mask_user(uint32_t state) {
    static bool first_call = true;
    if (first_call) {
        first_call = false;
        return true;
    }

    bool mac = state & 1;

    // Controller recognition follows the switch position alone (no FN needed).
    bool controller_changed = false;
    if (OSPROF_CONTROLLER_OFF_NOT_MAC) {
        if (!mac) {
            controller_changed = osprof_set_controller_recognition(false);
        } else if (OSPROF_CONTROLLER_ON_MAC) {
            controller_changed = osprof_set_controller_recognition(true);
        }
    }

    // The Mac/Windows layer has already been changed at this point, by Keychron's
    // own dip_switch_update_kb(), which runs first on every flip. Here we only deal
    // with the profile. With OSPROF_REQUIRE_FN, only a flip with FN held changes
    // it. layer_state holds the layers that are switched on on top of the default
    // layer, and while FN (a momentary layer key) is held it is not zero.
    if (!(OSPROF_REQUIRE_FN && layer_state == 0)) {
        profile_select(mac ? OSPROF_MAC_PROFILE : OSPROF_WIN_PROFILE, OSPROF_SHOW_INDICATION);
        osprof_last_profile = profile_get_current_index(); // not a manual change
    }

    osprof_reboot_if_needed(controller_changed);
    return true;
}

// Runs on every pass of the keyboard's main loop. Notices when the profile has
// been changed by hand (Fn + P + number, a profile key, or Keychron Launcher) and
// makes controller recognition follow it: on for the gamepad profile, off for any
// other. The comparison is a single byte, so this costs next to nothing.
void housekeeping_task_user(void) {
    if (!OSPROF_CONTROLLER_FOLLOWS_PROFILE) return;

    uint8_t current = profile_get_current_index();
    if (osprof_last_profile == 0xFF) { // first run: just remember, it's not a change
        osprof_last_profile = current;
        return;
    }
    if (current == osprof_last_profile) return;

    osprof_last_profile = current;
    osprof_reboot_if_needed(osprof_set_controller_recognition(current == OSPROF_MAC_PROFILE));
}
