# Yamaha01v96i_ReaperHUI
Yamaha 01V96i / 01V96 — Native 16-Channel Control Surface for REAPER

<img width="3456" height="4608" alt="IMG_20261228_113904_228" src="https://github.com/user-attachments/assets/68f8d450-828c-4b6f-abbe-d5964f735b4c" />

DISCLAIMER

Designed by a human, code written by AI. There may be errors and inaccuracies.
Use at your own risk. Tested on Yamaha 01v96i;

compatibility with older versions is not guaranteed.
Help with improvement or optimization is welcome!


OVERVIEW

A native C++ Control Surface extension plugin for REAPER providing full
two-way 16-channel hardware integration for Yamaha 01V96i, 01V96 V2,
01V96VCM, and 01V96 digital mixers — with zero external bridges, virtual
MIDI cables, or third-party scripts required.
Built with pure C++ and Win32 API, the plugin uses less than 2 MB of RAM and
virtually 0% CPU (< 0.1%), making it rock-solid even on older studio PCs.

KEY FEATURES

<img width="1914" height="1080" alt="Безымянный" src="https://github.com/user-attachments/assets/d3767c4b-cb5a-4ca6-ab85-f9ea35684c01" />

1. Real-Time 16-Channel HUI Control:
	• Simultaneous dual-bank HUI communication (Ports 1-2, 3-4, 5-6, or 7-8).
	• Full 14-bit motorized fader resolution (0 .. 16352) calibrated to match
the console's physical "0 dB" silkscreen mark (= 0.00 dB in REAPER).
	• Two-way synchronization for SEL, ON (Mute), and SOLO buttons with full
LED state retention across bank shifts and project switches.
2. Dynamic Assignable Fader 15 & 16 Slots (Master / Pan):
	• Instantly repurpose the rightmost motorized faders into dedicated Master
Volume and/or Selected Track Pan controllers while keeping contiguous
left-to-right channel numbering:
		• Mode 1: Channels 1–15 + Fader 16 = Master Volume
		• Mode 2: Channels 1–15 + Fader 16 = Selected Track Pan
		• Mode 3: Channels 1–14 + Fader 15 = Master Volume & Fader 16 = Pan
		• Mode 4: Channels 1–14 + Fader 15 = Pan & Fader 16 = Master Volume
	• Automatically adjusts the Bank +/- shift step (16 <-> 15 <-> 14 channels),
clears/restores active bank track colors in REAPER for unassigned slots,
and keeps motors synchronized when adjusting Master or Pan via mouse.
	• Toggleable both from the button mapping matrix (Double-Tap / Hold) and
directly from the console's physical User Defined Keys.
3. 96-Action Programmable Button Matrix (Double-Tap & Hold):
	• Every channel button (SEL, SOLO, ON x 16) supports two extra gestures in
addition to a standard single click:
		• Double-Tap (fast double press < 320 ms)
		• Hold (press and hold >= 550 ms)
	• Triggering a Double-Tap or Hold action automatically restores the track's
original selection, mute, or solo state so nothing is accidentally toggled.
	• Configurable per individual channel (1..16) or globally across all
channels at once (All 1-16).
	• "Global actions on Hold only" option cleanly separates track-specific
actions (Double-Tap) from project/master actions (Hold).
	• Includes "Custom MIDI Action (Learn)" to map any command from REAPER's
Action List (outputs unique Note On messages on MIDI Channel 15).
4. Smart Selected-Track Volume Linking:
	• "Motor Saving (Safe)" mode: slave faders stay still under your fingers
while moving the master fader and snap into place upon release.
	• "Real-time (Follow)" mode: all linked faders move simultaneously.
5. Visual Feedback on Console Display & REAPER Mixer:
	• Automatic RGB coloring of active bank channels in REAPER's MCP/TCP,
safely restoring original track colors on exit.
	• Save and load custom color palettes and button mappings to/from a
portable preset file (*.y01v).
	• Displays the selected track's name (centered) or "MULTIPLE TRACKS (N)"
on the console's INSERT display frame (completely clearing the default
"01V96i has gone Off-Line..." banner).
	• Real-time pan visualization on the 16 virtual V-Pots (CHANNEL tab).
	• Displays selected track volume, pan, Master volume, and project playback
progress on the 4 virtual V-Pots (INSERT tab).
	• Live project timecode readout (COUNTER / TIME CODE) and 16-channel peak
level metering (METER tab).
<img width="4608" height="3456" alt="IMG_20261228_114200_054" src="https://github.com/user-attachments/assets/dae47f47-fd7e-4d93-a21c-1823edb77422" />

INSTALLATION & SETUP

1. Install the official Yamaha USB-MIDI Driver and connect your console.
2. Copy "reaper_yamaha_01v96i.dll" into REAPER's UserPlugins folder:
	• Open REAPER -> Options -> Show REAPER resource path in explorer/finder.
	• Open the "UserPlugins" subfolder and paste the DLL file there.
	• Restart REAPER.
3. Disable the console's HUI MIDI ports in REAPER's standard MIDI Devices to
prevent port conflicts:
	• Options -> Preferences -> Audio -> MIDI Devices.
	• Make sure "Yamaha 01V96i-1" and "Yamaha 01V96i-2" (or your chosen port
pair) are DISABLED in both Inputs and Outputs.
4. Add the Control Surface in REAPER:
	• Options -> Preferences -> Control/OSC/web -> Add.
	• Select "Yamaha 01V96i / 01V96 (16-Ch Native HUI + RGB)".
	• Choose your MIDI port pair (default: Ports 1 & 2) and configure options.
5. (Recommended) Set REAPER's fader range maximum to +10.0 dB:
	• Options -> Preferences -> Appearance -> Track Control Panels ->
Volume fader range -> Max: 10.0 dB (matches the console's scale).
6. On the Yamaha 01V96i / 01V96 console:
	• Go to DIO/SETUP -> MIDI/HOST and set the DAW protocol to "ProTools"
(HUI) on USB Ports 1-2.
	• Press the "REMOTE" layer button on the mixer's top panel.


USER DEFINED KEYS MAPPING (DIO/SETUP -> USER DEFINE -> DAW)

• Native Transport & Bank Controls (work out of the box):
PLAY, STOP, REC, REW, FF, LOOP, BANK+, BANK-
• Dynamic Fader 15 & 16 Mode Toggles (Master / Pan):
	• DAW WIN STATUS   -> Toggle Fader 16 = Master
	• DAW WIN MEM-LOC  -> Toggle Fader 15 = Master & 16 = Pan
	• DAW WIN MIX/EDIT -> Toggle Fader 16 = Pan
	• DAW WIN INSERT   -> Toggle Fader 15 = Pan & 16 = Master
• All other DAW commands (RTZ, END, UNDO, SAVE, MARKER, etc.) are translated
into unique MIDI Note On messages on MIDI Channel 16 (Ch 16) for binding
via REAPER Action List -> Add (MIDI Learn).

HARDWARE & FIRMWARE NOTES (YAMAHA 01V96i LIMITATIONS)

1. PARAMETER WHEEL & Virtual Screen Encoders:
	• In REMOTE (ProTools / HUI) mode, the Yamaha 01V96i firmware does not
transmit MIDI data from the physical Data Wheel (including SCRUB mode).
The on-screen encoders in the CHANNEL and INSERT tabs are receive-only
visual indicators driven by DAW feedback.
2. Upper Fader Motor Travel in HUI Mode:
	• In the 01V96i motor controller firmware, the maximum HUI value (16352)
parks slightly below the top mechanical bumper (+10 dB). This is a
built-in hardware behavior of the mixer's HUI mode across all DAWs.
3. Console Display Character Set:
	• The built-in LCD font on the Yamaha 01V96i supports standard ASCII
characters only. Non-ASCII characters in track names are displayed as "_".
