#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#define REAPERAPI_IMPLEMENT
#define REAPERAPI_MINIMAL
#define REAPERAPI_WANT_GetExtState
#define REAPERAPI_WANT_SetExtState
#define REAPERAPI_WANT_CountTracks
#define REAPERAPI_WANT_GetTrack
#define REAPERAPI_WANT_GetMasterTrack
#define REAPERAPI_WANT_IsTrackVisible
#define REAPERAPI_WANT_IsTrackSelected
#define REAPERAPI_WANT_GetMediaTrackInfo_Value
#define REAPERAPI_WANT_SetMediaTrackInfo_Value
#define REAPERAPI_WANT_GetSetMediaTrackInfo_String
#define REAPERAPI_WANT_GetTrackColor
#define REAPERAPI_WANT_SetTrackColor
#define REAPERAPI_WANT_SetTrackSelected
#define REAPERAPI_WANT_CountTrackMediaItems
#define REAPERAPI_WANT_GetTrackMediaItem
#define REAPERAPI_WANT_GetMediaItemInfo_Value
#define REAPERAPI_WANT_SetMediaItemInfo_Value
#define REAPERAPI_WANT_TrackFX_GetChainVisible
#define REAPERAPI_WANT_TrackFX_SetOpen
#define REAPERAPI_WANT_GetProjectLength
#define REAPERAPI_WANT_GetPlayState
#define REAPERAPI_WANT_GetPlayPosition
#define REAPERAPI_WANT_GetCursorPosition
#define REAPERAPI_WANT_Track_GetPeakInfo
#define REAPERAPI_WANT_SetEditCurPos
#define REAPERAPI_WANT_ColorToNative
#define REAPERAPI_WANT_TrackList_AdjustWindows
#define REAPERAPI_WANT_UpdateArrange
#define REAPERAPI_WANT_EnumProjects
#define REAPERAPI_WANT_Main_OnCommand
#define REAPERAPI_WANT_kbd_OnMidiEvent
#define REAPERAPI_WANT_CSurf_OnPlay
#define REAPERAPI_WANT_CSurf_OnStop
#define REAPERAPI_WANT_CSurf_OnRecord
#define REAPERAPI_WANT_CSurf_OnRew
#define REAPERAPI_WANT_CSurf_OnFwd
#define REAPERAPI_WANT_CSurf_OnVolumeChange
#define REAPERAPI_WANT_CSurf_OnVolumeChangeEx
#define REAPERAPI_WANT_CSurf_OnPanChange
#define REAPERAPI_WANT_CSurf_OnSelectedChange
#define REAPERAPI_WANT_CSurf_OnMuteChange
#define REAPERAPI_WANT_CSurf_OnSoloChange

#include "reaper_plugin.h"
#include "reaper_plugin_functions.h"

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

typedef std::vector<int> IntList;
typedef std::vector<DWORD> DwordList;
typedef std::vector<char> CharList;
typedef std::vector<MediaTrack*> TrackList;

enum SpecialFaderMode {
    FMODE_CHANNEL = 0,
    FMODE_MASTER  = 1,
    FMODE_PAN     = 2
};

enum ButtonActionId {
    ACT_NONE = 0,
    ACT_LOC_RESET_VOL = 1,
    ACT_LOC_EXCL_SOLO = 2,
    ACT_LOC_REC_ARM = 3,
    ACT_LOC_PHASE = 4,
    ACT_LOC_FX_CHAIN = 5,
    ACT_LOC_FOLDER_COLLAPSE = 6,
    ACT_LOC_FX_BYPASS = 7,
    ACT_LOC_ROUTING = 8,
    ACT_GLOB_UNMUTE_ALL = 100,
    ACT_GLOB_UNSOLO_ALL = 101,
    ACT_GLOB_DISARM_ALL = 102,
    ACT_GLOB_METRONOME = 103,
    ACT_GLOB_UNDO = 104,
    ACT_GLOB_SAVE = 105,
    ACT_GLOB_MASTER_0DB = 106,
    ACT_GLOB_MASTER_MUTE = 107,
    ACT_GLOB_MASTER_MONO = 108,
    ACT_GLOB_MASTER_FX_OPEN = 109,
    ACT_GLOB_MASTER_FX_BYPASS = 110,
    ACT_GLOB_SEL_PAN_LEFT = 111,
    ACT_GLOB_SEL_PAN_RIGHT = 112,
    ACT_GLOB_SEL_PAN_CENTER = 113,
    ACT_GLOB_POS_START = 114,
    ACT_GLOB_POS_MIDDLE = 115,
    ACT_GLOB_POS_END = 116,
    ACT_GLOB_CUSTOM_MIDI = 117,
    ACT_GLOB_UNSELECT_ALL = 118,
    ACT_GLOB_TOGGLE_F16_MASTER = 119,
    ACT_GLOB_TOGGLE_F15_MASTER = 120,
    ACT_GLOB_TOGGLE_F16_PAN = 121,
    ACT_GLOB_TOGGLE_F15_PAN = 122
};

struct ActionItem {
    int id;
    bool isGlobal;
    const char* name;
};

static const ActionItem g_AllActions[] = {
    { ACT_NONE,                   false, "None" },
    { ACT_LOC_RESET_VOL,          false, "[Local] Reset Volume to 0.0 dB" },
    { ACT_LOC_EXCL_SOLO,          false, "[Local] Exclusive Solo (Only This)" },
    { ACT_LOC_REC_ARM,            false, "[Local] Toggle Record Arm" },
    { ACT_LOC_PHASE,              false, "[Local] Toggle Phase (Polarity)" },
    { ACT_LOC_FX_CHAIN,           false, "[Local] Open / Close Track FX" },
    { ACT_LOC_FOLDER_COLLAPSE,    false, "[Local] Toggle Folder Collapse" },
    { ACT_LOC_FX_BYPASS,          false, "[Local] Toggle Track FX Bypass" },
    { ACT_LOC_ROUTING,            false, "[Local] Open Track Routing Window" },
    { ACT_GLOB_UNMUTE_ALL,        true,  "[Global] Unmute All Tracks" },
    { ACT_GLOB_UNSOLO_ALL,        true,  "[Global] Unsolo All Tracks" },
    { ACT_GLOB_UNSELECT_ALL,      true,  "[Global] Unselect All Tracks" },
    { ACT_GLOB_DISARM_ALL,        true,  "[Global] Disarm All Tracks" },
    { ACT_GLOB_METRONOME,         true,  "[Global] Toggle Metronome" },
    { ACT_GLOB_UNDO,              true,  "[Global] Undo" },
    { ACT_GLOB_SAVE,              true,  "[Global] Save Project" },
    { ACT_GLOB_MASTER_0DB,        true,  "[Global] Reset Master Volume to 0 dB" },
    { ACT_GLOB_MASTER_MUTE,       true,  "[Global] Toggle Master Mute" },
    { ACT_GLOB_MASTER_MONO,       true,  "[Global] Toggle Master Mono / Stereo" },
    { ACT_GLOB_MASTER_FX_OPEN,    true,  "[Global] Open / Close Master FX" },
    { ACT_GLOB_MASTER_FX_BYPASS,  true,  "[Global] Toggle Master FX Bypass" },
    { ACT_GLOB_SEL_PAN_LEFT,      true,  "[Global] Selected Track Pan 100% Left" },
    { ACT_GLOB_SEL_PAN_RIGHT,     true,  "[Global] Selected Track Pan 100% Right" },
    { ACT_GLOB_SEL_PAN_CENTER,    true,  "[Global] Selected Track Pan Center" },
    { ACT_GLOB_POS_START,         true,  "[Global] Go to Project Start (Home)" },
    { ACT_GLOB_POS_MIDDLE,        true,  "[Global] Go to Project Middle" },
    { ACT_GLOB_POS_END,           true,  "[Global] Go to Project End" },
    { ACT_GLOB_TOGGLE_F16_MASTER, true,  "[Global] Toggle Fader 16 = Master" },
    { ACT_GLOB_TOGGLE_F15_MASTER, true,  "[Global] Toggle Fader 15 = Master & 16 = Pan" },
    { ACT_GLOB_TOGGLE_F16_PAN,    true,  "[Global] Toggle Fader 16 = Pan" },
    { ACT_GLOB_TOGGLE_F15_PAN,    true,  "[Global] Toggle Fader 15 = Pan & 16 = Master" },
    { ACT_GLOB_CUSTOM_MIDI,       true,  "[Global] Custom MIDI Action (Learn)" }
};

static const int g_AllActionsCount = (int)(sizeof(g_AllActions) / sizeof(g_AllActions[1 - 1]));

static COLORREF GetDefaultFaderColor(int idx) {
    switch (idx) {
        case 0:  return RGB(200, 45,  45);
        case 1:  return RGB(35,  105, 200);
        case 2:  return RGB(40,  155, 65);
        case 3:  return RGB(200, 165, 30);
        case 4:  return RGB(155, 55,  185);
        case 5:  return RGB(25,  155, 165);
        case 6:  return RGB(210, 100, 30);
        case 7:  return RGB(195, 65,  125);
        case 8:  return RGB(155, 35,  35);
        case 9:  return RGB(45,  75,  165);
        case 10: return RGB(85,  155, 45);
        case 11: return RGB(185, 130, 45);
        case 12: return RGB(110, 55,  165);
        case 13: return RGB(40,  135, 120);
        case 14: return RGB(175, 75,  45);
        default: return RGB(130, 130, 145);
    }
}

static COLORREF g_ChannelColors[16];
static bool g_EnableColoring = true;
static bool g_LinkSelectedVolume = true;
static int g_LinkModeIndex = 0; // 0 = Motor Saving (Safe), 1 = Real-time (Follow)
static int g_BankStep = 16;
static int g_Fader15Mode = FMODE_CHANNEL; // 0=Channel, 1=Master, 2=Pan
static int g_Fader16Mode = FMODE_CHANNEL; // 0=Channel, 1=Master, 2=Pan
static int g_PortPairIndex = 0;
static bool g_GlobalOnHoldOnly = true;
static int g_BtnMap[6][16];
static COLORREF g_CustomColors[16];
static volatile LONG g_SettingsDirty = 0;
static volatile LONG g_PortsDirty = 0;

static const char* EXT_SECTION = "Yamaha01V96i_Native";
static const char* EXT_ORIG_COLOR = "P_EXT:YamahaCSI_OrigColor";

static int ClampBankStep(int step) {
    if (step < 1) return 1;
    if (step > 16) return 16;
    return step;
}

static int GetActiveChannelCount() {
    if (g_Fader15Mode != FMODE_CHANNEL) return 14;
    if (g_Fader16Mode != FMODE_CHANNEL) return 15;
    return 16;
}

static bool IsSlotChannel(int slot) {
    if (slot < 14) return true;
    if (slot == 14) return (g_Fader15Mode == FMODE_CHANNEL && g_Fader16Mode == FMODE_CHANNEL) || (g_Fader15Mode == FMODE_CHANNEL && g_Fader16Mode != FMODE_CHANNEL);
    if (slot == 15) return (g_Fader15Mode == FMODE_CHANNEL && g_Fader16Mode == FMODE_CHANNEL);
    return false;
}

static void ResetDefaultButtonMap() {
    for (int col = 0; col < 6; ++col) {
        for (int ch = 0; ch < 16; ++ch) {
            g_BtnMap[col][ch] = ACT_NONE;
        }
    }
}

static void LoadPluginSettings() {
    const char* enStr = GetExtState(EXT_SECTION, "EnableColoring");
    g_EnableColoring = (enStr && enStr[1 - 1] != '\0') ? (atoi(enStr) != 0) : true;

    const char* linkStr = GetExtState(EXT_SECTION, "LinkSelectedVolume");
    g_LinkSelectedVolume = (linkStr && linkStr[1 - 1] != '\0') ? (atoi(linkStr) != 0) : true;

    const char* modeStr = GetExtState(EXT_SECTION, "LinkModeIndex");
    g_LinkModeIndex = (modeStr && modeStr[1 - 1] != '\0' && atoi(modeStr) == 1) ? 1 : 0;

    const char* stepStr = GetExtState(EXT_SECTION, "BankStep");
    g_BankStep = (stepStr && stepStr[1 - 1] != '\0') ? ClampBankStep(atoi(stepStr)) : 16;

    const char* f15Str = GetExtState(EXT_SECTION, "Fader15Mode");
    if (f15Str && f15Str[1 - 1] != '\0') {
        int m = atoi(f15Str);
        g_Fader15Mode = (m >= 0 && m <= 2) ? m : FMODE_CHANNEL;
    } else {
        g_Fader15Mode = FMODE_CHANNEL;
    }

    const char* f16Str = GetExtState(EXT_SECTION, "Fader16Mode");
    if (f16Str && f16Str[1 - 1] != '\0') {
        int m = atoi(f16Str);
        g_Fader16Mode = (m >= 0 && m <= 2) ? m : FMODE_CHANNEL;
    } else {
        g_Fader16Mode = FMODE_CHANNEL;
    }

    const char* pairStr = GetExtState(EXT_SECTION, "PortPairIndex");
    if (pairStr && pairStr[1 - 1] != '\0') {
        int p = atoi(pairStr);
        g_PortPairIndex = (p >= 0 && p <= 3) ? p : 0;
    } else {
        g_PortPairIndex = 0;
    }

    const char* holdStr = GetExtState(EXT_SECTION, "GlobalOnHoldOnly");
    g_GlobalOnHoldOnly = (holdStr && holdStr[1 - 1] != '\0') ? (atoi(holdStr) != 0) : true;

for (int i = 0; i < 16; ++i) {
std::string key = "Color_" + std::to_string(i);
const char* val = GetExtState(EXT_SECTION, key.c_str());
g_ChannelColors[i] = (val && val[1 - 1] != '\0') ? (COLORREF)strtoul(val, nullptr, 10) : GetDefaultFaderColor(i);
}
ResetDefaultButtonMap();
for (int col = 0; col < 6; ++col) {
for (int ch = 0; ch < 16; ++ch) {
std::string key = "BtnMap_" + std::to_string(col) + "_" + std::to_string(ch);
const char* val = GetExtState(EXT_SECTION, key.c_str());
if (val && val[1 - 1] != '\0') {
g_BtnMap[col][ch] = atoi(val);
}
}
}
}
static void SavePluginSettings(bool portsChanged) {
SetExtState(EXT_SECTION, "EnableColoring", g_EnableColoring ? "1" : "0", true);
SetExtState(EXT_SECTION, "LinkSelectedVolume", g_LinkSelectedVolume ? "1" : "0", true);
SetExtState(EXT_SECTION, "LinkModeIndex", std::to_string(g_LinkModeIndex).c_str(), true);
SetExtState(EXT_SECTION, "BankStep", std::to_string(ClampBankStep(g_BankStep)).c_str(), true);
SetExtState(EXT_SECTION, "Fader15Mode", std::to_string(g_Fader15Mode).c_str(), true);
SetExtState(EXT_SECTION, "Fader16Mode", std::to_string(g_Fader16Mode).c_str(), true);
SetExtState(EXT_SECTION, "PortPairIndex", std::to_string(g_PortPairIndex).c_str(), true);
SetExtState(EXT_SECTION, "GlobalOnHoldOnly", g_GlobalOnHoldOnly ? "1" : "0", true);
for (int i = 0; i < 16; ++i) {
std::string key = "Color_" + std::to_string(i);
std::string val = std::to_string((unsigned long)g_ChannelColors[i]);
SetExtState(EXT_SECTION, key.c_str(), val.c_str(), true);
}
for (int col = 0; col < 6; ++col) {
for (int ch = 0; ch < 16; ++ch) {
std::string key = "BtnMap_" + std::to_string(col) + "_" + std::to_string(ch);
std::string val = std::to_string(g_BtnMap[col][ch]);
SetExtState(EXT_SECTION, key.c_str(), val.c_str(), true);
}
}
InterlockedExchange(&g_SettingsDirty, 1);
if (portsChanged) {
InterlockedExchange(&g_PortsDirty, 1);
}
}
static void ToggleSpecialFaderMode(int slotIdx, int targetMode) {
    int prevActive = GetActiveChannelCount();

    if (slotIdx == 15) {
        // Кнопки для 16-го фейдера (одиночный спец-режим: 15 каналов + 16-й фейдер)
        if (g_Fader15Mode == FMODE_CHANNEL && g_Fader16Mode == targetMode) {
            g_Fader16Mode = FMODE_CHANNEL;
        } else {
            g_Fader15Mode = FMODE_CHANNEL;
            g_Fader16Mode = targetMode;
        }
    } else if (slotIdx == 14) {
        // Кнопки для 15-го фейдера (парный спец-режим: 14 каналов + 15-й и 16-й фейдеры)
        int paired16Mode = (targetMode == FMODE_MASTER) ? FMODE_PAN : FMODE_MASTER;
        if (g_Fader15Mode == targetMode && g_Fader16Mode == paired16Mode) {
            g_Fader15Mode = FMODE_CHANNEL;
            g_Fader16Mode = FMODE_CHANNEL;
        } else {
            g_Fader15Mode = targetMode;
            g_Fader16Mode = paired16Mode;
        }
    }

    int newActive = GetActiveChannelCount();
    if (g_BankStep == prevActive || g_BankStep > newActive) {
        g_BankStep = newActive;
    }
    SavePluginSettings(false);
}

static void ResetDefaultColors() {
for (int i = 0; i < 16; ++i) {
g_ChannelColors[i] = GetDefaultFaderColor(i);
}
}
static bool SaveColorPresetToFile(HWND hwnd) {
char filePath[MAX_PATH] = "Yamaha01V96i_Preset.y01v";
OPENFILENAMEA ofn;
ZeroMemory(&ofn, sizeof(ofn));
ofn.lStructSize = sizeof(ofn);
ofn.hwndOwner = hwnd;
ofn.lpstrFilter = "Yamaha 01V96i Preset (.y01v)\0.y01v\0All Files (.)\0*.*\0";
ofn.lpstrFile = filePath;
ofn.nMaxFile = MAX_PATH;
ofn.lpstrDefExt = "y01v";
ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
if (!GetSaveFileNameA(&ofn)) return false;
FILE* f = nullptr;
if (fopen_s(&f, filePath, "w") != 0 || !f) return false;
fprintf(f, "[Yamaha01V96i_Preset]\n");
fprintf(f, "GlobalOnHoldOnly=%d\n", g_GlobalOnHoldOnly ? 1 : 0);
for (int i = 0; i < 16; ++i) {
COLORREF c = g_ChannelColors[i];
fprintf(f, "Fader_%02d=%d,%d,%d\n", i + 1, (int)GetRValue(c), (int)GetGValue(c), (int)GetBValue(c));
}
for (int col = 0; col < 6; ++col) {
for (int ch = 0; ch < 16; ++ch) {
fprintf(f, "Map_%d_%02d=%d\n", col, ch + 1, g_BtnMap[col][ch]);
}
}
fclose(f);
return true;
}
static bool LoadColorPresetFromFile(HWND hwnd) {
char filePath[MAX_PATH] = "";
OPENFILENAMEA ofn;
ZeroMemory(&ofn, sizeof(ofn));
ofn.lStructSize = sizeof(ofn);
ofn.hwndOwner = hwnd;
ofn.lpstrFilter = "Yamaha 01V96i Preset (.y01v)\0.y01v\0All Files (.)\0*.*\0";
ofn.lpstrFile = filePath;
ofn.nMaxFile = MAX_PATH;
ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
if (!GetOpenFileNameA(&ofn)) return false;
FILE* f = nullptr;
if (fopen_s(&f, filePath, "r") != 0 || !f) return false;
char line[100 + 28];
while (fgets(line, sizeof(line), f)) {
int holdFlag = 0;
int idx = 0, r = 0, g = 0, b = 0;
int col = 0, ch = 0, act = 0;
if (sscanf_s(line, "GlobalOnHoldOnly=%d", &holdFlag) == 1) {
g_GlobalOnHoldOnly = (holdFlag != 0);
} else if (sscanf_s(line, "Fader_%d=%d,%d,%d", &idx, &r, &g, &b) == 4) {
if (idx >= 1 && idx <= 16) {
if (r < 0) r = 0; if (r > 255) r = 255;
if (g < 0) g = 0; if (g > 255) g = 255;
if (b < 0) b = 0; if (b > 255) b = 255;
g_ChannelColors[idx - 1] = RGB(r, g, b);
}
} else if (sscanf_s(line, "Map_%d_%d=%d", &col, &ch, &act) == 3) {
if (col >= 0 && col < 6 && ch >= 1 && ch <= 16) {
g_BtnMap[col][ch - 1] = act;
}
}
}
fclose(f);
return true;
}
static void ExecuteMappedButtonAction(int actionId, MediaTrack* targetTrack, int colIndex, int slotIndex) {
if (actionId == ACT_NONE) return;
switch (actionId) {
case ACT_LOC_RESET_VOL:
if (targetTrack) CSurf_OnVolumeChangeEx(targetTrack, 1.0, false, g_LinkSelectedVolume);
break;
case ACT_LOC_EXCL_SOLO:
if (targetTrack) {
Main_OnCommand(40340, 0);
CSurf_OnSoloChange(targetTrack, 1);
}
break;
case ACT_LOC_REC_ARM:
if (targetTrack) {
int arm = (int)GetMediaTrackInfo_Value(targetTrack, "I_RECARM");
SetMediaTrackInfo_Value(targetTrack, "I_RECARM", arm == 0 ? 1.0 : 0.0);
}
break;
case ACT_LOC_PHASE:
if (targetTrack) {
int phase = (int)GetMediaTrackInfo_Value(targetTrack, "B_PHASE");
SetMediaTrackInfo_Value(targetTrack, "B_PHASE", phase == 0 ? 1.0 : 0.0);
}
break;
case ACT_LOC_FX_CHAIN:
if (targetTrack) {
int vis = TrackFX_GetChainVisible(targetTrack);
TrackFX_SetOpen(targetTrack, 0, vis == -1);
}
break;
case ACT_LOC_FOLDER_COLLAPSE:
if (targetTrack) {
int folderDepth = (int)GetMediaTrackInfo_Value(targetTrack, "I_FOLDERDEPTH");
if (folderDepth == 1) {
int comp = (int)GetMediaTrackInfo_Value(targetTrack, "I_FOLDERCOMPACT");
SetMediaTrackInfo_Value(targetTrack, "I_FOLDERCOMPACT", (comp + 1) % 3);
}
}
break;
case ACT_LOC_FX_BYPASS:
if (targetTrack) {
int fxEn = (int)GetMediaTrackInfo_Value(targetTrack, "I_FXEN");
SetMediaTrackInfo_Value(targetTrack, "I_FXEN", fxEn == 0 ? 1.0 : 0.0);
}
break;
case ACT_LOC_ROUTING:
if (targetTrack) {
SetTrackSelected(targetTrack, true);
Main_OnCommand(40293, 0);
}
break;
case ACT_GLOB_UNMUTE_ALL:
Main_OnCommand(40339, 0);
break;
case ACT_GLOB_UNSOLO_ALL:
Main_OnCommand(40340, 0);
break;
case ACT_GLOB_UNSELECT_ALL:
Main_OnCommand(40297, 0);
break;
case ACT_GLOB_DISARM_ALL:
Main_OnCommand(40491, 0);
break;
case ACT_GLOB_METRONOME:
Main_OnCommand(40364, 0);
break;
case ACT_GLOB_UNDO:
Main_OnCommand(40029, 0);
break;
case ACT_GLOB_SAVE:
Main_OnCommand(40026, 0);
break;
case ACT_GLOB_MASTER_0DB: {
MediaTrack* master = GetMasterTrack(nullptr);
if (master) CSurf_OnVolumeChange(master, 1.0, false);
break;
}
case ACT_GLOB_MASTER_MUTE: {
MediaTrack* master = GetMasterTrack(nullptr);
if (master) {
bool mute = GetMediaTrackInfo_Value(master, "B_MUTE") != 0.0;
CSurf_OnMuteChange(master, !mute);
}
break;
}
case ACT_GLOB_MASTER_MONO:
Main_OnCommand(40917, 0);
break;
case ACT_GLOB_MASTER_FX_OPEN: {
MediaTrack* master = GetMasterTrack(nullptr);
if (master) {
int vis = TrackFX_GetChainVisible(master);
TrackFX_SetOpen(master, 0, vis == -1);
}
break;
}
case ACT_GLOB_MASTER_FX_BYPASS: {
MediaTrack* master = GetMasterTrack(nullptr);
if (master) {
int fxEn = (int)GetMediaTrackInfo_Value(master, "I_FXEN");
SetMediaTrackInfo_Value(master, "I_FXEN", fxEn == 0 ? 1.0 : 0.0);
}
break;
}
case ACT_GLOB_SEL_PAN_LEFT: {
int total = CountTracks(nullptr);
for (int i = 0; i < total; ++i) {
MediaTrack* tr = GetTrack(nullptr, i);
if (tr && IsTrackSelected(tr)) CSurf_OnPanChange(tr, -1.0, false);
}
break;
}
case ACT_GLOB_SEL_PAN_RIGHT: {
int total = CountTracks(nullptr);
for (int i = 0; i < total; ++i) {
MediaTrack* tr = GetTrack(nullptr, i);
if (tr && IsTrackSelected(tr)) CSurf_OnPanChange(tr, 1.0, false);
}
break;
}
case ACT_GLOB_SEL_PAN_CENTER: {
int total = CountTracks(nullptr);
for (int i = 0; i < total; ++i) {
MediaTrack* tr = GetTrack(nullptr, i);
if (tr && IsTrackSelected(tr)) CSurf_OnPanChange(tr, 0.0, false);
}
break;
}
case ACT_GLOB_POS_START:
SetEditCurPos(0.0, true, false);
break;
case ACT_GLOB_POS_MIDDLE: {
double len = GetProjectLength(nullptr);
SetEditCurPos(len * 0.5, true, false);
break;
}
case ACT_GLOB_POS_END: {
double len = GetProjectLength(nullptr);
SetEditCurPos(len, true, false);
break;
}
case ACT_GLOB_TOGGLE_F16_MASTER:
ToggleSpecialFaderMode(10 + 5, FMODE_MASTER);
break;
case ACT_GLOB_TOGGLE_F15_MASTER:
ToggleSpecialFaderMode(10 + 4, FMODE_MASTER);
break;
case ACT_GLOB_TOGGLE_F16_PAN:
ToggleSpecialFaderMode(10 + 5, FMODE_PAN);
break;
case ACT_GLOB_TOGGLE_F15_PAN:
ToggleSpecialFaderMode(10 + 4, FMODE_PAN);
break;
case ACT_GLOB_CUSTOM_MIDI: {
int note = (colIndex * 16 + slotIndex) & 0x7F;
MIDI_event_t midiEv;
midiEv.frame_offset = 0;
midiEv.size = 3;
unsigned char* m = midiEv.midi_message;
*(m + 0) = 0x9E;
*(m + 1) = (unsigned char)note;
*(m + 2) = 0x7F;
kbd_OnMidiEvent(&midiEv, -1);
break;
}
}
}
class LockFreeMidiQueue {
public:
    enum { CAPACITY = 2048 };
    LockFreeMidiQueue() : head_(0), tail_(0), buffer_(CAPACITY, 0) {}

    bool Push(DWORD msg) {
        LONG head = head_;
        LONG next = (head + 1) % CAPACITY;
        if (next == tail_) return false;
        buffer_[head] = msg;
        InterlockedExchange(&head_, next);
        return true;
    }

    bool Pop(DWORD& msg) {
        LONG tail = tail_;
        if (tail == head_) return false;
        msg = buffer_[tail];
        InterlockedExchange(&tail_, (tail + 1) % CAPACITY);
        return true;
    }

    void Clear() {
        InterlockedExchange(&tail_, head_);
    }

private:
    DwordList buffer_;
    volatile LONG head_;
    volatile LONG tail_;
};

struct IncomingHuiEvent {
    enum Type {
        FADER_MOVE,
        FADER_RELEASE,
        BTN_SELECT_PRESS,
        BTN_SELECT_RELEASE,
        BTN_MUTE_PRESS,
        BTN_MUTE_RELEASE,
        BTN_SOLO_PRESS,
        BTN_SOLO_RELEASE,
        BANK_LEFT,
        BANK_RIGHT,
        TRANSPORT_PLAY,
        TRANSPORT_STOP,
        TRANSPORT_REC,
        TRANSPORT_REW,
        TRANSPORT_FWD,
        TRANSPORT_LOOP,
        TOGGLE_F16_MASTER,
        TOGGLE_F15_MASTER,
        TOGGLE_F16_PAN,
        TOGGLE_F15_PAN,
        RAW_USER_MIDI
    };
    Type type;
    int channel;
    int value14;
    DWORD rawMsg;
};

typedef std::vector<IncomingHuiEvent> EventList;

class IncomingEventQueue {
public:
    enum { CAPACITY = 512 };
    IncomingEventQueue() : head_(0), tail_(0), buffer_(CAPACITY) {}

    bool Push(const IncomingHuiEvent& ev) {
        LONG head = head_;
        LONG next = (head + 1) % CAPACITY;
        if (next == tail_) return false;
        buffer_[head] = ev;
        InterlockedExchange(&head_, next);
        return true;
    }

    bool Pop(IncomingHuiEvent& ev) {
        LONG tail = tail_;
        if (tail == head_) return false;
        ev = buffer_[tail];
        InterlockedExchange(&tail_, (tail + 1) % CAPACITY);
        return true;
    }

private:
    EventList buffer_;
    volatile LONG head_;
    volatile LONG tail_;
};

static bool MatchesYamahaPort(const char* devName, int portNumber) {
    if (!devName) return false;
    std::string suffix = "-" + std::to_string(portNumber);
    bool isYamaha = (strstr(devName, "01V96") != nullptr) || (strstr(devName, "Yamaha") != nullptr);
    if (!isYamaha) return false;

    size_t len = strlen(devName);
    if (len >= suffix.size()) {
        if (strcmp(devName + len - suffix.size(), suffix.c_str()) == 0) return true;
    }
    return false;
}

static int FindYamahaInDevice(int portNumber) {
    UINT count = midiInGetNumDevs();
    MIDIINCAPSA caps;
    for (UINT i = 0; i < count; ++i) {
        if (midiInGetDevCapsA(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR) {
            if (MatchesYamahaPort(caps.szPname, portNumber)) return (int)i;
        }
    }
    return -1;
}

static int FindYamahaOutDevice(int portNumber) {
    UINT count = midiOutGetNumDevs();
    MIDIOUTCAPSA caps;
    for (UINT i = 0; i < count; ++i) {
        if (midiOutGetDevCapsA(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR) {
            if (MatchesYamahaPort(caps.szPname, portNumber)) return (int)i;
        }
    }
    return -1;
}

                                                                         static const double HUI_MAX_VAL = 16352.0;

static const double HUI_RX_MAX = 16352.0; // Максимум, который пульт шлёт в компьютер
static const double HUI_TX_MAX = 16128.0; // Безопасный потолок мотора пульта без отката вниз

static double Hui14ToReaperVol(int val14) {
    if (val14 <= 0) return 0.0;
    if (val14 > 16352) val14 = 16352;
    double norm = (double)val14 / HUI_RX_MAX;

    const double ZERO_DB_NORM = 0.7525;
    const double MINUS_20_NORM = 0.44;
    const double MINUS_40_NORM = 0.21;

    if (fabs(norm - ZERO_DB_NORM) < 0.005) {
        return 1.0; // Точный 0.00 dB на риске "0" пульта
    }

    double dB = 0.0;
    if (norm >= ZERO_DB_NORM) {
        dB = ((norm - ZERO_DB_NORM) / (1.0 - ZERO_DB_NORM)) * 10.0;
    } else if (norm >= MINUS_20_NORM) {
        dB = -20.0 + ((norm - MINUS_20_NORM) / (ZERO_DB_NORM - MINUS_20_NORM)) * 20.0;
    } else if (norm >= MINUS_40_NORM) {
        dB = -40.0 + ((norm - MINUS_40_NORM) / (MINUS_20_NORM - MINUS_40_NORM)) * 20.0;
    } else {
        dB = -90.0 + (norm / MINUS_40_NORM) * 50.0;
    }

    if (dB <= -90.0) return 0.0;
    return pow(10.0, dB / 20.0);
}

static int ReaperVolToHui14(double vol) {
    if (vol <= 0.00003162277) return 0;
    double dB = 20.0 * log10(vol);
    if (dB > 10.0) dB = 10.0;

    const double ZERO_DB_NORM = 0.7525;
    const double MINUS_20_NORM = 0.44;
    const double MINUS_40_NORM = 0.21;

    double norm = 0.0;
    if (dB >= 0.0) {
        norm = ZERO_DB_NORM + (dB / 10.0) * (1.0 - ZERO_DB_NORM);
    } else if (dB >= -20.0) {
        norm = MINUS_20_NORM + ((dB + 20.0) / 20.0) * (ZERO_DB_NORM - MINUS_20_NORM);
    } else if (dB >= -40.0) {
        norm = MINUS_40_NORM + ((dB + 40.0) / 20.0) * (MINUS_20_NORM - MINUS_40_NORM);
    } else {
        norm = ((dB + 90.0) / 50.0) * MINUS_40_NORM;
    }

    if (norm < 0.0) norm = 0.0;
    if (norm > 1.0) norm = 1.0;
    int val14 = (int)(norm * 16352.0 + 0.5);
    if (val14 > 16352) val14 = 16352;
    return val14;


}

static double Hui14ToPan(int val14) {
    if (val14 <= 0) return -1.0;
    if (val14 >= 16352) return 1.0;
    double pan = ((double)val14 / 8176.0) - 1.0;
    if (fabs(pan) < 0.015) return 0.0;
    if (pan < -1.0) pan = -1.0;
    if (pan > 1.0) pan = 1.0;
    return pan;
}

static int PanToHui14(double pan) {
    if (pan <= -1.0) return 0;
    if (pan >= 1.0) return 16352;
    int val14 = (int)((pan + 1.0) * 8176.0 + 0.5);
    if (val14 < 0) val14 = 0;
    if (val14 > 16352) val14 = 16352;
    return val14;
}



class YamahaHuiBank {
public:
    YamahaHuiBank(int portNumber, int chOffset, IncomingEventQueue* inQueue)
        : portNumber_(portNumber), chOffset_(chOffset), inQueue_(inQueue),
          hIn_(nullptr), hOut_(nullptr), connected_(false), portError_(false),
          currentZone_(0), faderMsb_(8, 0), running_(true) {
        wakeEvent_ = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        senderThread_ = std::thread(&YamahaHuiBank::SenderLoop, this);
    }

    ~YamahaHuiBank() {
        running_ = false;
        if (wakeEvent_) SetEvent(wakeEvent_);
        if (senderThread_.joinable()) senderThread_.join();
        Close();
        if (wakeEvent_) CloseHandle(wakeEvent_);
    }

    void SetPortNumber(int portNumber) {
        if (portNumber_ != portNumber) {
            portNumber_ = portNumber;
            Close();
        }
    }

    bool Init() {
        Close();
        int inId = FindYamahaInDevice(portNumber_);
        int outId = FindYamahaOutDevice(portNumber_);
        if (inId < 0 || outId < 0) return false;

        if (midiInOpen(&hIn_, inId, (DWORD_PTR)&YamahaHuiBank::MidiInCallback, (DWORD_PTR)this, CALLBACK_FUNCTION) != MMSYSERR_NOERROR) {
            hIn_ = nullptr;
            return false;
        }
        if (midiOutOpen(&hOut_, outId, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            midiInClose(hIn_);
            hIn_ = nullptr;
            hOut_ = nullptr;
            return false;
        }

        midiInStart(hIn_);
        outQueue_.Clear();
        currentZone_ = 0;
        portError_ = false;
        connected_ = true;
        return true;
    }

    void Close() {
        connected_ = false;
        if (hIn_) {
            midiInStop(hIn_);
            midiInReset(hIn_);
            midiInClose(hIn_);
            hIn_ = nullptr;
        }
        if (hOut_) {
            midiOutReset(hOut_);
            midiOutClose(hOut_);
            hOut_ = nullptr;
        }
    }

    bool CheckAndPing() {
        if (!connected_ || portError_ || FindYamahaInDevice(portNumber_) < 0) {
            return Init();
        }
        SendShort(0x90, 0x00, 0x00);
        return !portError_;
    }

    void SendFader14(int localCh, int val14) {
        if (!connected_ || localCh < 0 || localCh > 7) return;
        if (val14 < 0) val14 = 0;
        if (val14 > 16383) val14 = 16383;
        int msb = (val14 >> 7) & 0x7F;
        int lsb = val14 & 0x7F;
        SendShort(0xB0, (BYTE)localCh, (BYTE)msb);
        SendShort(0xB0, (BYTE)(0x20 + localCh), (BYTE)lsb);
    }

    void SendLed(int localCh, int btnCode, bool on) {
        if (!connected_ || localCh < 0 || localCh > 7) return;
        SendShort(0xB0, 0x0C, (BYTE)localCh);
        SendShort(0xB0, 0x2C, (BYTE)((on ? 0x40 : 0x00) | btnCode));
    }

    void SendMeter(int localCh, int level0to12) {
        if (!connected_ || localCh < 0 || localCh > 7) return;
        if (level0to12 < 0) level0to12 = 0;
        if (level0to12 > 12) level0to12 = 12;
        SendShort(0xA0, (BYTE)localCh, (BYTE)level0to12);
    }

    void SendPan(int localCh, double panMinus1ToPlus1) {
        if (!connected_ || localCh < 0 || localCh > 7) return;
        if (panMinus1ToPlus1 < -1.0) panMinus1ToPlus1 = -1.0;
        if (panMinus1ToPlus1 > 1.0) panMinus1ToPlus1 = 1.0;
        int step = (int)((panMinus1ToPlus1 + 1.0) * 5.0 + 0.5) + 1;
        if (step < 1) step = 1;
        if (step > 11) step = 11;
        SendShort(0xB0, (BYTE)(0x10 + localCh), (BYTE)step);
    }

    void SendTimecode(int h, int m, int s, int f) {
        if (!connected_ || !hOut_ || portError_) return;
        BYTE sysex[10 + 6];
        sysex[1 - 1] = 0xF0;
        sysex[1]     = 0x00;
        sysex[2]     = 0x00;
        sysex[3]     = 0x66;
        sysex[4]     = 0x05;
        sysex[5]     = 0x00;
        sysex[6]     = 0x11;
        sysex[7]     = (BYTE)(f % 10);
        sysex[8]     = (BYTE)(f / 10);
        sysex[9]     = (BYTE)(s % 10);
        sysex[10]    = (BYTE)(s / 10);
        sysex[11]    = (BYTE)(m % 10);
        sysex[12]    = (BYTE)(m / 10);
        sysex[13]    = (BYTE)(h % 10);
        sysex[14]    = (BYTE)(h / 10);
        sysex[15]    = 0xF7;

        MIDIHDR hdr;
        ZeroMemory(&hdr, sizeof(hdr));
        hdr.lpData = (LPSTR)sysex;
        hdr.dwBufferLength = sizeof(sysex);
        if (midiOutPrepareHeader(hOut_, &hdr, sizeof(hdr)) == MMSYSERR_NOERROR) {
            midiOutLongMsg(hOut_, &hdr, sizeof(hdr));
            midiOutUnprepareHeader(hOut_, &hdr, sizeof(hdr));
        }
    }

    void SendDisplayBlock(BYTE blockIdx, const char* tenChars) {
        if (!connected_ || !hOut_ || portError_) return;
        BYTE sysex[10 + 9];
        sysex[1 - 1] = 0xF0;
        sysex[1]     = 0x00;
        sysex[2]     = 0x00;
        sysex[3]     = 0x66;
        sysex[4]     = 0x05;
        sysex[5]     = 0x00;
        sysex[6]     = 0x12;
        sysex[7]     = blockIdx;

        for (int i = 0; i < 10; ++i) sysex[8 + i] = ' ';
        if (tenChars) {
            for (int i = 0; i < 10 && tenChars[i] != '\0'; ++i) {
                unsigned char c = (unsigned char)tenChars[i];
sysex[8 + i] = (c >= 32 && c <= 126) ? c : '_';
}
}
sysex[18] = 0xF7;
MIDIHDR hdr;
ZeroMemory(&hdr, sizeof(hdr));
hdr.lpData = (LPSTR)sysex;
hdr.dwBufferLength = sizeof(sysex);
if (midiOutPrepareHeader(hOut_, &hdr, sizeof(hdr)) == MMSYSERR_NOERROR) {
midiOutLongMsg(hOut_, &hdr, sizeof(hdr));
midiOutUnprepareHeader(hOut_, &hdr, sizeof(hdr));
}
}
void SendInsertDisplay(const char* line1, const char* line2) {
char full[80 + 1];
memset(full, ' ', 80);
full[80] = '\0';
if (line1) {
for (int i = 0; i < 40 && line1[i] != '\0'; ++i) full[i] = line1[i];
}
if (line2) {
for (int i = 0; i < 40 && line2[i] != '\0'; ++i) full[40 + i] = line2[i];
}
for (BYTE blk = 0; blk < 8; ++blk) {
SendDisplayBlock(blk, full + blk * 10);
}
}
void SendInsertPot(int pot0to3, int step1to11) {
if (!connected_ || pot0to3 < 0 || pot0to3 > 3) return;
if (step1to11 < 1) step1to11 = 1;
if (step1to11 > 11) step1to11 = 11;
SendShort(0xB0, (BYTE)(0x18 + pot0to3), (BYTE)step1to11);
}
bool IsConnected() const { return connected_; }
private:
void SendShort(BYTE status, BYTE d1, BYTE d2) {
if (!connected_ || portError_) return;
DWORD msg = (DWORD)status | ((DWORD)d1 << 8) | ((DWORD)d2 << 16);
outQueue_.Push(msg);
if (wakeEvent_) SetEvent(wakeEvent_);
}
    void SenderLoop() {
        DWORD lastBgPing = GetTickCount();
        while (running_) {
            if (wakeEvent_) WaitForSingleObject(wakeEvent_, 40);
            DWORD msg;
            while (outQueue_.Pop(msg)) {
                if (hOut_ && connected_) {
                    if (midiOutShortMsg(hOut_, msg) != MMSYSERR_NOERROR) {
                        portError_ = true;
                    }
                }
            }
            DWORD now = GetTickCount();
            if (connected_ && hOut_ && !portError_ && (now - lastBgPing >= 800)) {
                lastBgPing = now;
                DWORD pingMsg = 0x00000090; // 0x90, 0x00, 0x00 (HUI Active Sensing)
                if (midiOutShortMsg(hOut_, pingMsg) != MMSYSERR_NOERROR) {
                    portError_ = true;
                }
            }
        }
    }
static void CALLBACK MidiInCallback(HMIDIIN hMidiIn, UINT wMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2) {
if (wMsg != MIM_DATA) return;
YamahaHuiBank* self = reinterpret_cast<YamahaHuiBank*>(dwInstance);
if (!self || !self->connected_) return;
DWORD msg = (DWORD)dwParam1;
BYTE status = msg & 0xFF;
BYTE d1 = (msg >> 8) & 0xFF;
BYTE d2 = (msg >> 16) & 0xFF;
if (status == 0xB0) {
if (d1 == 0x0F) {
self->currentZone_ = d2;
return;
} else if (d1 <= 0x07) {
self->faderMsb_[d1] = d2;
return;
} else if (d1 >= 0x20 && d1 <= 0x27) {
int localCh = d1 - 0x20;
int val14 = ((self->faderMsb_[localCh] & 0x7F) << 7) | (d2 & 0x7F);
IncomingHuiEvent ev;
ev.type = IncomingHuiEvent::FADER_MOVE;
ev.channel = self->chOffset_ + localCh;
ev.value14 = val14;
ev.rawMsg = msg;
self->inQueue_->Push(ev);
return;
} else if (d1 == 0x2F) {
bool press = (d2 & 0x40) != 0;
int btn = d2 & 0x0F;
if (self->currentZone_ >= 0 && self->currentZone_ <= 7) {
int globalCh = self->chOffset_ + self->currentZone_;
IncomingHuiEvent ev;
ev.channel = globalCh;
ev.value14 = 0;
ev.rawMsg = msg;
if (btn == 0x00 && !press) {
ev.type = IncomingHuiEvent::FADER_RELEASE;
self->inQueue_->Push(ev);
} else if (btn == 0x01) {
ev.type = press ? IncomingHuiEvent::BTN_SELECT_PRESS : IncomingHuiEvent::BTN_SELECT_RELEASE;
self->inQueue_->Push(ev);
} else if (btn == 0x02) {
ev.type = press ? IncomingHuiEvent::BTN_MUTE_PRESS : IncomingHuiEvent::BTN_MUTE_RELEASE;
self->inQueue_->Push(ev);
} else if (btn == 0x03) {
ev.type = press ? IncomingHuiEvent::BTN_SOLO_PRESS : IncomingHuiEvent::BTN_SOLO_RELEASE;
self->inQueue_->Push(ev);
}
return;
} else if (self->currentZone_ == 0x09 && press) {
// 4 User Defined Keys в твоём точном порядке:
// 1) DAW WIN STATUS (0x04)   -> Fader 16 = Master
// 2) DAW WIN MEM-LOC (0x03)  -> Fader 15 = Master
// 3) DAW WIN MIX/EDIT (0x00) -> Fader 16 = Pan (игнорируем парный 0x01)
// 4) DAW WIN INSERT (0x05)   -> Fader 15 = Pan
if (btn == 0x01) return;
IncomingHuiEvent ev;
ev.channel = 0;
ev.value14 = 0;
ev.rawMsg = msg;
if (btn == 0x04) { ev.type = IncomingHuiEvent::TOGGLE_F16_MASTER; self->inQueue_->Push(ev); return; }
if (btn == 0x03) { ev.type = IncomingHuiEvent::TOGGLE_F15_MASTER; self->inQueue_->Push(ev); return; }
if (btn == 0x00) { ev.type = IncomingHuiEvent::TOGGLE_F16_PAN;    self->inQueue_->Push(ev); return; }
if (btn == 0x05) { ev.type = IncomingHuiEvent::TOGGLE_F15_PAN;    self->inQueue_->Push(ev); return; }
} else if (self->currentZone_ == 0x0A && press) {
IncomingHuiEvent ev;
ev.channel = 0;
ev.value14 = 0;
ev.rawMsg = msg;
if (btn == 0x01) { ev.type = IncomingHuiEvent::BANK_LEFT; self->inQueue_->Push(ev); }
else if (btn == 0x03) { ev.type = IncomingHuiEvent::BANK_RIGHT; self->inQueue_->Push(ev); }
return;
} else if (self->currentZone_ == 0x0E && press) {
IncomingHuiEvent ev;
ev.channel = 0;
ev.value14 = 0;
ev.rawMsg = msg;
if (btn == 0x00) { ev.type = IncomingHuiEvent::TRANSPORT_LOOP; self->inQueue_->Push(ev); }
else if (btn == 0x01) { ev.type = IncomingHuiEvent::TRANSPORT_STOP; self->inQueue_->Push(ev); }
else if (btn == 0x02) { ev.type = IncomingHuiEvent::TRANSPORT_PLAY; self->inQueue_->Push(ev); }
else if (btn == 0x03) { ev.type = IncomingHuiEvent::TRANSPORT_REW;  self->inQueue_->Push(ev); }
else if (btn == 0x04) { ev.type = IncomingHuiEvent::TRANSPORT_FWD;  self->inQueue_->Push(ev); }
else if (btn == 0x05) { ev.type = IncomingHuiEvent::TRANSPORT_REC;  self->inQueue_->Push(ev); }
return;
}
if (press) {
int note = ((self->currentZone_ & 0x0F) << 3) | (btn & 0x07);
DWORD synthNoteOn = 0x9F | ((note & 0x7F) << 8) | (0x7F << 16);
IncomingHuiEvent ev;
ev.type = IncomingHuiEvent::RAW_USER_MIDI;
ev.channel = self->chOffset_;
ev.value14 = 0;
ev.rawMsg = synthNoteOn;
self->inQueue_->Push(ev);
}
return;
}
}
if (status == 0x90 && d1 == 0x00 && (d2 == 0x00 || d2 == 0x7F)) {
return;
}
IncomingHuiEvent ev;
ev.type = IncomingHuiEvent::RAW_USER_MIDI;
ev.channel = self->chOffset_;
ev.value14 = 0;
ev.rawMsg = msg;
self->inQueue_->Push(ev);
}
int portNumber_;
int chOffset_;
IncomingEventQueue* inQueue_;
HMIDIIN hIn_;
HMIDIOUT hOut_;
HANDLE wakeEvent_;
volatile bool connected_;
volatile bool portError_;
int currentZone_;
IntList faderMsb_;
LockFreeMidiQueue outQueue_;
std::thread senderThread_;
volatile bool running_;
};
class Yamaha01V96iSurface : public IReaperControlSurface {
public:
Yamaha01V96iSurface()
: bank1_(1, 0, &inQueue_),
bank2_(2, 8, &inQueue_),
bankOffset_(0), lastPingTick_(0), ignoreFaderUntilTick_(0),
ignoreSlotUntilTick_(16, 0), lastSlaveVal_(16, -1),
needConfirmEcho_(16, 0), lastMoveTick_(16, 0),
activeMasterSlot_(-1),
lastProj_(nullptr), lastVisibleCount_(-1),
needFullSync_(true), needColorRefresh_(true), inUiRefresh_(false),
btnPressTick_(3, DwordList(16, 0)),
btnIsDown_(3, IntList(16, 0)),
btnHoldFired_(3, IntList(16, 0)),
btnLastTapTick_(3, DwordList(16, 0)),
btnPrevSelState_(16, 0) {
LoadPluginSettings();
ApplyPortPairFromSettings();
}
~Yamaha01V96iSurface() override {
RestoreProjectColors(nullptr);
}
const char* GetTypeString() override { return "YAMAHA_01V96I_NATIVE"; }
const char* GetDescString() override { return "Yamaha 01V96i / 01V96 (16-Ch Native HUI + RGB)"; }
const char* GetConfigString() override { return "1"; }
void Run() override {
DWORD now = GetTickCount();
        static DWORD s_prevRunTick = 0;
        if (s_prevRunTick != 0 && (now - s_prevRunTick > 1500)) {
            ApplyPortPairFromSettings();
            std::fill(needConfirmEcho_.begin(), needConfirmEcho_.end(), 0);
            ignoreFaderUntilTick_ = now + 450;
            needFullSync_ = true;
            needColorRefresh_ = true;
        }
        s_prevRunTick = now;
if (InterlockedExchange(&g_PortsDirty, 0) != 0) {
ApplyPortPairFromSettings();
ignoreFaderUntilTick_ = now + 350;
needFullSync_ = true;
}
if (InterlockedExchange(&g_SettingsDirty, 0) != 0) {
needFullSync_ = true;
needColorRefresh_ = true;
}
if (activeMasterSlot_ >= 0 && (now - lastMoveTick_[activeMasterSlot_] >= 150)) {
activeMasterSlot_ = -1;
}
TrackList vis = GetVisibleMcpTracks();
bool visDirty = false;
for (int btnType = 0; btnType < 3; ++btnType) {
for (int slot = 0; slot < 16; ++slot) {
if (btnIsDown_[btnType][slot] != 0 && btnHoldFired_[btnType][slot] == 0) {
if (now - btnPressTick_[btnType][slot] >= 550) {
btnHoldFired_[btnType][slot] = 1;
int colIdx = 3 + btnType;
int actionId = g_BtnMap[colIdx][slot];
int trIdx = bankOffset_ + slot;
MediaTrack* tr = (IsSlotChannel(slot) && trIdx >= 0 && trIdx < (int)vis.size()) ? vis[trIdx] : nullptr;
if (actionId != ACT_NONE) {
RevertSingleButtonToggle(btnType, tr, vis);
ExecuteMappedButtonAction(actionId, tr, colIdx, slot);
visDirty = true;
}
}
}
}
}
IncomingHuiEvent ev;
while (inQueue_.Pop(ev)) {
if (ev.type == IncomingHuiEvent::TRANSPORT_PLAY) {
CSurf_OnPlay();
continue;
} else if (ev.type == IncomingHuiEvent::TRANSPORT_STOP) {
CSurf_OnStop();
continue;
} else if (ev.type == IncomingHuiEvent::TRANSPORT_REC) {
CSurf_OnRecord();
continue;
} else if (ev.type == IncomingHuiEvent::TRANSPORT_REW) {
CSurf_OnRew(1);
continue;
} else if (ev.type == IncomingHuiEvent::TRANSPORT_FWD) {
CSurf_OnFwd(1);
continue;
} else if (ev.type == IncomingHuiEvent::TRANSPORT_LOOP) {
Main_OnCommand(1068, 0);
continue;
} else if (ev.type == IncomingHuiEvent::TOGGLE_F16_MASTER) {
ToggleSpecialFaderMode(10 + 5, FMODE_MASTER);
continue;
} else if (ev.type == IncomingHuiEvent::TOGGLE_F15_MASTER) {
ToggleSpecialFaderMode(10 + 4, FMODE_MASTER);
continue;
} else if (ev.type == IncomingHuiEvent::TOGGLE_F16_PAN) {
ToggleSpecialFaderMode(10 + 5, FMODE_PAN);
continue;
} else if (ev.type == IncomingHuiEvent::TOGGLE_F15_PAN) {
ToggleSpecialFaderMode(10 + 4, FMODE_PAN);
continue;
} else if (ev.type == IncomingHuiEvent::RAW_USER_MIDI) {
MIDI_event_t midiEv;
midiEv.frame_offset = 0;
BYTE st = (BYTE)(ev.rawMsg & 0xFF);
midiEv.size = ((st & 0xF0) == 0xC0 || (st & 0xF0) == 0xD0) ? 2 : 3;
unsigned char* m = midiEv.midi_message;
*(m + 0) = st;
*(m + 1) = (unsigned char)((ev.rawMsg >> 8) & 0xFF);
*(m + 2) = (unsigned char)((ev.rawMsg >> 16) & 0xFF);
kbd_OnMidiEvent(&midiEv, -1);
continue;
}
if (visDirty) {
vis = GetVisibleMcpTracks();
visDirty = false;
}
int step = ClampBankStep(g_BankStep);
int activeChannels = GetActiveChannelCount();
if (ev.type == IncomingHuiEvent::BANK_LEFT) {
int next = bankOffset_ - step;
if (next < 0) next = 0;
if (next != bankOffset_) {
bankOffset_ = next;
activeMasterSlot_ = -1;
std::fill(needConfirmEcho_.begin(), needConfirmEcho_.end(), 0);
ignoreFaderUntilTick_ = now + 350;
needFullSync_ = true;
needColorRefresh_ = true;
}
} else if (ev.type == IncomingHuiEvent::BANK_RIGHT) {
int maxOff = (int)vis.size() - activeChannels;
if (maxOff < 0) maxOff = 0;
int next = bankOffset_ + step;
if (next > maxOff) next = maxOff;
if (next != bankOffset_) {
bankOffset_ = next;
activeMasterSlot_ = -1;
std::fill(needConfirmEcho_.begin(), needConfirmEcho_.end(), 0);
ignoreFaderUntilTick_ = now + 350;
needFullSync_ = true;
needColorRefresh_ = true;
}
} else {
int slot = ev.channel;
int idx = bankOffset_ + slot;
MediaTrack* tr = (IsSlotChannel(slot) && idx >= 0 && idx < (int)vis.size()) ? vis[idx] : nullptr;
int slotSpecialMode = (slot == 14) ? g_Fader15Mode : ((slot == 15) ? g_Fader16Mode : FMODE_CHANNEL);
if (ev.type == IncomingHuiEvent::FADER_MOVE) {
if ((int)(now - ignoreFaderUntilTick_) < 0) continue;
if ((int)(now - ignoreSlotUntilTick_[slot]) < 0) continue;
if (slotSpecialMode == FMODE_MASTER) {
activeMasterSlot_ = slot;
lastMoveTick_[slot] = now;
needConfirmEcho_[slot] = 1;
MediaTrack* master = GetMasterTrack(nullptr);
if (master) {
double newVol = Hui14ToReaperVol(ev.value14);
CSurf_OnVolumeChange(master, newVol, false);
}
} else if (slotSpecialMode == FMODE_PAN) {
activeMasterSlot_ = slot;
lastMoveTick_[slot] = now;
needConfirmEcho_[slot] = 1;
double newPan = Hui14ToPan(ev.value14);
int total = CountTracks(nullptr);
for (int i = 0; i < total; ++i) {
MediaTrack* selTr = GetTrack(nullptr, i);
if (selTr && IsTrackSelected(selTr)) {
CSurf_OnPanChange(selTr, newPan, false);
}
}
} else if (tr) {
activeMasterSlot_ = slot;
lastMoveTick_[slot] = now;
needConfirmEcho_[slot] = 1;
double newVol = Hui14ToReaperVol(ev.value14);
CSurf_OnVolumeChangeEx(tr, newVol, false, g_LinkSelectedVolume);
}
} else if (ev.type == IncomingHuiEvent::FADER_RELEASE) {
needConfirmEcho_[slot] = 0;
if (activeMasterSlot_ == slot) {
activeMasterSlot_ = -1;
}
} else if (ev.type == IncomingHuiEvent::BTN_SELECT_PRESS) {
HandleChannelButtonPress(0, slot, tr, vis, now);
visDirty = true;
} else if (ev.type == IncomingHuiEvent::BTN_SELECT_RELEASE) {
HandleChannelButtonRelease(0, slot);
} else if (ev.type == IncomingHuiEvent::BTN_SOLO_PRESS) {
HandleChannelButtonPress(1, slot, tr, vis, now);
visDirty = true;
} else if (ev.type == IncomingHuiEvent::BTN_SOLO_RELEASE) {
HandleChannelButtonRelease(1, slot);
} else if (ev.type == IncomingHuiEvent::BTN_MUTE_PRESS) {
HandleChannelButtonPress(2, slot, tr, vis, now);
visDirty = true;
} else if (ev.type == IncomingHuiEvent::BTN_MUTE_RELEASE) {
HandleChannelButtonRelease(2, slot);
}
}
}
if (visDirty) {
vis = GetVisibleMcpTracks();
}
int activeChannels = GetActiveChannelCount();
for (int slot = 0; slot < 16; ++slot) {
int confirmDelay = 45;
if (needConfirmEcho_[slot] != 0 && (now - lastMoveTick_[slot] >= (DWORD)confirmDelay)) {
needConfirmEcho_[slot] = 0;
int slotSpecialMode = (slot == 14) ? g_Fader15Mode : ((slot == 15) ? g_Fader16Mode : FMODE_CHANNEL);
if (slotSpecialMode == FMODE_MASTER) {
MediaTrack* master = GetMasterTrack(nullptr);
double mVol = master ? GetMediaTrackInfo_Value(master, "D_VOL") : 1.0;
int val14 = ReaperVolToHui14(mVol);
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
} else if (slotSpecialMode == FMODE_PAN) {
MediaTrack* selTr = GetFirstSelectedTrack();
double pan = selTr ? GetMediaTrackInfo_Value(selTr, "D_PAN") : 0.0;
int val14 = PanToHui14(pan);
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
} else if (IsSlotChannel(slot)) {
int idx = bankOffset_ + slot;
if (idx >= 0 && idx < (int)vis.size()) {
double vol = GetMediaTrackInfo_Value(vis[idx], "D_VOL");
int val14 = ReaperVolToHui14(vol);
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
}
}
}
}
ReaProject* curProj = EnumProjects(-1, nullptr, 0);
if (curProj != lastProj_) {
if (lastProj_) RestoreProjectColors(lastProj_);
lastProj_ = curProj;
bankOffset_ = 0;
lastVisibleCount_ = -1;
std::fill(needConfirmEcho_.begin(), needConfirmEcho_.end(), 0);
ignoreFaderUntilTick_ = now + 350;
needFullSync_ = true;
needColorRefresh_ = true;
}
if ((int)vis.size() != lastVisibleCount_) {
int maxOff = (int)vis.size() - activeChannels;
if (maxOff < 0) maxOff = 0;
if (bankOffset_ > maxOff) bankOffset_ = maxOff;
std::fill(needConfirmEcho_.begin(), needConfirmEcho_.end(), 0);
ignoreFaderUntilTick_ = now + 350;
needFullSync_ = true;
needColorRefresh_ = true;
}
if (needFullSync_) {
bool doColors = needColorRefresh_;
needFullSync_ = false;
needColorRefresh_ = false;
ignoreFaderUntilTick_ = now + 350;
FullSyncToHardware(vis, doColors);
}
static DWORD s_lastMeterTick = 0;
if (now - s_lastMeterTick >= 60) {
s_lastMeterTick = now;
double posSec = (GetPlayState() & 1) ? GetPlayPosition() : GetCursorPosition();
if (posSec < 0.0) posSec = 0.0;
int totalSec = (int)posSec;
int hh = (totalSec / 3600) % 100;
int mm = (totalSec / 60) % 60;
int ss = totalSec % 60;
int ff = (int)((posSec - totalSec) * 30.0) % 30;
bank1_.SendTimecode(hh, mm, ss, ff);
bool isPlaying = (GetPlayState() & 1) != 0;
for (int slot = 0; slot < 16; ++slot) {
int lvl = 0;
int idx = bankOffset_ + slot;
if (isPlaying && IsSlotChannel(slot) && idx >= 0 && idx < (int)vis.size()) {
double pkL = Track_GetPeakInfo(vis[idx], 1 - 1);
double pkR = Track_GetPeakInfo(vis[idx], 1);
double pk = (pkL > pkR) ? pkL : pkR;
if (pk > 0.0001) {
double db = 20.0 * log10(pk);
if (db >= 0.0) lvl = 12;
else if (db > -60.0) lvl = (int)(((db + 60.0) / 60.0) * 11.0) + 1;
}
}
if (slot < 8) bank1_.SendMeter(slot, lvl);
else bank2_.SendMeter(slot - 8, lvl);
}
static std::string s_lastLine1 = "INIT", s_lastLine2 = "INIT";
char line1[40 + 1] = { 0 };
char line2[40 + 1] = { 0 };
int selCount = 0;
MediaTrack* firstSelTr = nullptr;
int totalTracks = CountTracks(nullptr);
for (int i = 0; i < totalTracks; ++i) {
MediaTrack* t = GetTrack(nullptr, i);
if (t && IsTrackSelected(t)) {
if (!firstSelTr) firstSelTr = t;
selCount++;
}
}
if (selCount > 0 && firstSelTr) {
char rawText[60 + 4] = { 0 };
if (selCount == 1) {
GetSetMediaTrackInfo_String(firstSelTr, "P_NAME", rawText, false);
} else {
snprintf(rawText, sizeof(rawText), "MULTIPLE TRACKS (%d)", selCount);
}
int len = (int)strlen(rawText);
if (len > 40) len = 40;
int leftPad = (40 - len) / 2;
memset(line1, ' ', 40);
line1[40] = '\0';
if (len > 0) {
memcpy(line1 + leftPad, rawText, len);
}
double vol = GetMediaTrackInfo_Value(firstSelTr, "D_VOL");
double pan = GetMediaTrackInfo_Value(firstSelTr, "D_PAN");
int volPot = (vol <= 0.0000316) ? 1 : (int)((20.0 * log10(vol) + 60.0) / 70.0 * 10.0 + 1.5);
int panPot = (int)((pan + 1.0) * 5.0 + 0.5) + 1;
bank1_.SendInsertPot(1 - 1, volPot);
bank1_.SendInsertPot(1, panPot);
} else {
bank1_.SendInsertPot(1 - 1, 1);
bank1_.SendInsertPot(1, 6);
}
MediaTrack* master = GetMasterTrack(nullptr);
double mVol = master ? GetMediaTrackInfo_Value(master, "D_VOL") : 1.0;
int mPot = (mVol <= 0.0000316) ? 1 : (int)((20.0 * log10(mVol) + 60.0) / 70.0 * 10.0 + 1.5);
bank1_.SendInsertPot(2, mPot);
double projLen = GetProjectLength(nullptr);
int posPot = (projLen > 0.1) ? ((int)((posSec / projLen) * 10.0 + 0.5) + 1) : 1;
bank1_.SendInsertPot(3, posPot);
if (s_lastLine1 != line1 || s_lastLine2 != line2) {
s_lastLine1 = line1;
s_lastLine2 = line2;
bank1_.SendInsertDisplay(line1, line2);
}
}
if (now - lastPingTick_ >= 900) {
lastPingTick_ = now;
bool was1 = bank1_.IsConnected();
bool was2 = bank2_.IsConnected();
bool ok1 = bank1_.CheckAndPing();
bool ok2 = bank2_.CheckAndPing();
if ((!was1 && ok1) || (!was2 && ok2)) {
ignoreFaderUntilTick_ = now + 350;
needFullSync_ = true;
needColorRefresh_ = false;
}
}
}
void SetTrackListChange() override {
if (inUiRefresh_) return;
needFullSync_ = true;
needColorRefresh_ = true;
}
void SetSurfaceVolume(MediaTrack* tr, double volume) override {
if (!tr) return;
MediaTrack* master = GetMasterTrack(nullptr);
if (tr == master) {
int mVal14 = ReaperVolToHui14(volume);
if (g_Fader15Mode == FMODE_MASTER && activeMasterSlot_ != 14) {
lastSlaveVal_[10 + 4] = mVal14;
SendFaderSlot(10 + 4, mVal14);
}
if (g_Fader16Mode == FMODE_MASTER && activeMasterSlot_ != 15) {
lastSlaveVal_[10 + 5] = mVal14;
SendFaderSlot(10 + 5, mVal14);
}
return;
}
TrackList vis = GetVisibleMcpTracks();
int slot = FindSlotForTrack(tr, vis);
if (slot < 0) return;
DWORD now = GetTickCount();
int val14 = ReaperVolToHui14(volume);
if (activeMasterSlot_ >= 0 && slot != activeMasterSlot_) {
ignoreSlotUntilTick_[slot] = now + 350;
lastMoveTick_[slot] = now;
needConfirmEcho_[slot] = 1;
if (g_LinkModeIndex == 0) {
return;
} else {
if (val14 != lastSlaveVal_[slot]) {
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
}
return;
}
}
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
}
void SetSurfaceSelected(MediaTrack* tr, bool selected) override {
TrackList vis = GetVisibleMcpTracks();
int slot = FindSlotForTrack(tr, vis);
if (slot >= 0) SendLedSlot(slot, 0x01, selected);
if (selected && tr) {
double pan = GetMediaTrackInfo_Value(tr, "D_PAN");
int val14 = PanToHui14(pan);
if (g_Fader15Mode == FMODE_PAN && activeMasterSlot_ != 14) {
lastSlaveVal_[10 + 4] = val14;
SendFaderSlot(10 + 4, val14);
}
if (g_Fader16Mode == FMODE_PAN && activeMasterSlot_ != 15) {
lastSlaveVal_[10 + 5] = val14;
SendFaderSlot(10 + 5, val14);
}
}
}
void SetSurfaceMute(MediaTrack* tr, bool mute) override {
TrackList vis = GetVisibleMcpTracks();
int slot = FindSlotForTrack(tr, vis);
if (slot >= 0) SendLedSlot(slot, 0x02, mute);
}
void SetSurfaceSolo(MediaTrack* tr, bool solo) override {
TrackList vis = GetVisibleMcpTracks();
int slot = FindSlotForTrack(tr, vis);
if (slot >= 0) SendLedSlot(slot, 0x03, solo);
}
void SetSurfacePan(MediaTrack* tr, double pan) override {
TrackList vis = GetVisibleMcpTracks();
int slot = FindSlotForTrack(tr, vis);
if (slot >= 0) SendPanSlot(slot, pan);
if (tr && IsTrackSelected(tr)) {
int val14 = PanToHui14(pan);
if (g_Fader15Mode == FMODE_PAN && activeMasterSlot_ != 14) {
lastSlaveVal_[10 + 4] = val14;
SendFaderSlot(10 + 4, val14);
}
if (g_Fader16Mode == FMODE_PAN && activeMasterSlot_ != 15) {
lastSlaveVal_[10 + 5] = val14;
SendFaderSlot(10 + 5, val14);
}
}
}
private:
MediaTrack* GetFirstSelectedTrack() {
int total = CountTracks(nullptr);
for (int i = 0; i < total; ++i) {
MediaTrack* tr = GetTrack(nullptr, i);
if (tr && IsTrackSelected(tr)) return tr;
}
return nullptr;
}
void ApplySingleButtonToggle(int btnType, MediaTrack* tr) {
if (!tr) return;
if (btnType == 0) {
CSurf_OnSelectedChange(tr, -1);
} else if (btnType == 1) {
int solo = (int)GetMediaTrackInfo_Value(tr, "I_SOLO");
CSurf_OnSoloChange(tr, solo == 0 ? 1 : 0);
} else if (btnType == 2) {
bool mute = GetMediaTrackInfo_Value(tr, "B_MUTE") != 0.0;
CSurf_OnMuteChange(tr, !mute);
}
}
void RevertSingleButtonToggle(int btnType, MediaTrack* tr, const TrackList& vis) {
if (!tr) return;
if (btnType == 0) {
int slot = FindSlotForTrack(tr, vis);
bool wasSelected = (slot >= 0 && slot < 16) ? (btnPrevSelState_[slot] != 0) : false;
SetTrackSelected(tr, wasSelected);
if (slot >= 0) SendLedSlot(slot, 0x01, wasSelected);
} else {
ApplySingleButtonToggle(btnType, tr);
}
}
void HandleChannelButtonPress(int btnType, int slot, MediaTrack* tr, const TrackList& vis, DWORD now) {
btnIsDown_[btnType][slot] = 1;
btnHoldFired_[btnType][slot] = 0;
btnPressTick_[btnType][slot] = now;
if (btnType == 0 && tr && slot >= 0 && slot < 16) {
btnPrevSelState_[slot] = IsTrackSelected(tr) ? 1 : 0;
}
int doubleTapAction = g_BtnMap[btnType][slot];
if (doubleTapAction != ACT_NONE && btnLastTapTick_[btnType][slot] != 0 && (now - btnLastTapTick_[btnType][slot] <= 320)) {
btnLastTapTick_[btnType][slot] = 0;
btnHoldFired_[btnType][slot] = 1;
RevertSingleButtonToggle(btnType, tr, vis);
ExecuteMappedButtonAction(doubleTapAction, tr, btnType, slot);
} else {
btnLastTapTick_[btnType][slot] = now;
ApplySingleButtonToggle(btnType, tr);
}
}
void HandleChannelButtonRelease(int btnType, int slot) {
btnIsDown_[btnType][slot] = 0;
}
void ApplyPortPairFromSettings() {
int firstPort = g_PortPairIndex * 2 + 1;
bank1_.SetPortNumber(firstPort);
bank2_.SetPortNumber(firstPort + 1);
bank1_.Init();
bank2_.Init();
}
TrackList GetVisibleMcpTracks() {
TrackList list;
int total = CountTracks(nullptr);
list.reserve(total);
for (int i = 0; i < total; ++i) {
MediaTrack* tr = GetTrack(nullptr, i);
if (tr && IsTrackVisible(tr, true)) {
list.push_back(tr);
}
}
return list;
}
int FindSlotForTrack(MediaTrack* target, const TrackList& vis) {
if (!target) return -1;
int activeChannels = GetActiveChannelCount();
for (int slot = 0; slot < activeChannels; ++slot) {
int idx = bankOffset_ + slot;
if (idx >= (int)vis.size()) break;
if (vis[idx] == target) return slot;
}
return -1;
}
void SendFaderSlot(int slot, int val14) {
if (slot < 8) bank1_.SendFader14(slot, val14);
else bank2_.SendFader14(slot - 8, val14);
}
void SendLedSlot(int slot, int btnCode, bool on) {
if (slot < 8) bank1_.SendLed(slot, btnCode, on);
else bank2_.SendLed(slot - 8, btnCode, on);
}
void SendPanSlot(int slot, double pan) {
if (slot < 8) bank1_.SendPan(slot, pan);
else bank2_.SendPan(slot - 8, pan);
}
void RestoreProjectColors(ReaProject* proj) {
int total = CountTracks(proj);
CharList buf(64, '\0');
for (int i = 0; i < total; ++i) {
MediaTrack* tr = GetTrack(proj, i);
if (!tr) continue;
buf.assign(64, '\0');
if (GetSetMediaTrackInfo_String(tr, EXT_ORIG_COLOR, buf.data(), false) && buf.front() != '\0') {
int origColor = atoi(buf.data());
SetTrackColor(tr, origColor);
char emptyStr = '\0';
GetSetMediaTrackInfo_String(tr, EXT_ORIG_COLOR, &emptyStr, true);
}
}
}
void UpdateBankColors(const TrackList& vis) {
inUiRefresh_ = true;
RestoreProjectColors(nullptr);
lastVisibleCount_ = (int)vis.size();
if (!g_EnableColoring) {
TrackList_AdjustWindows(false);
UpdateArrange();
inUiRefresh_ = false;
return;
}
int neutralItemColor = ColorToNative(185, 185, 185) | 0x1000000;
CharList buf(64, '\0');
int activeChannels = GetActiveChannelCount();
for (int slot = 0; slot < activeChannels; ++slot) {
int idx = bankOffset_ + slot;
if (idx >= (int)vis.size()) break;
MediaTrack* tr = vis[idx];
buf.assign(64, '\0');
if (!GetSetMediaTrackInfo_String(tr, EXT_ORIG_COLOR, buf.data(), false) || buf.front() == '\0') {
int curColor = GetTrackColor(tr);
std::string colorStr = std::to_string(curColor);
CharList writable(colorStr.begin(), colorStr.end());
writable.push_back('\0');
GetSetMediaTrackInfo_String(tr, EXT_ORIG_COLOR, writable.data(), true);
}
int itemCount = CountTrackMediaItems(tr);
for (int j = 0; j < itemCount; ++j) {
MediaItem* item = GetTrackMediaItem(tr, j);
if (item && GetMediaItemInfo_Value(item, "I_CUSTOMCOLOR") == 0.0) {
SetMediaItemInfo_Value(item, "I_CUSTOMCOLOR", (double)neutralItemColor);
}
}
COLORREF c = g_ChannelColors[slot];
int trackColor = ColorToNative(GetRValue(c), GetGValue(c), GetBValue(c)) | 0x1000000;
SetTrackColor(tr, trackColor);
}
TrackList_AdjustWindows(false);
UpdateArrange();
inUiRefresh_ = false;
}
void SyncSpecialFaderSlot(int slot, int mode) {
if (mode == FMODE_MASTER) {
MediaTrack* master = GetMasterTrack(nullptr);
double mVol = master ? GetMediaTrackInfo_Value(master, "D_VOL") : 1.0;
int val14 = ReaperVolToHui14(mVol);
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
SendPanSlot(slot, 0.0);
} else if (mode == FMODE_PAN) {
MediaTrack* selTr = GetFirstSelectedTrack();
double pan = selTr ? GetMediaTrackInfo_Value(selTr, "D_PAN") : 0.0;
int val14 = PanToHui14(pan);
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
SendPanSlot(slot, pan);
} else {
lastSlaveVal_[slot] = 0;
SendFaderSlot(slot, 0);
SendPanSlot(slot, 0.0);
}
SendLedSlot(slot, 0x01, false);
SendLedSlot(slot, 0x02, false);
SendLedSlot(slot, 0x03, false);
}
void FullSyncToHardware(const TrackList& vis, bool updateColors) {
if (updateColors) {
UpdateBankColors(vis);
}
for (int slot = 0; slot < 16; ++slot) {
if (IsSlotChannel(slot)) {
int idx = bankOffset_ + slot;
if (idx < (int)vis.size()) {
MediaTrack* tr = vis[idx];
double vol = GetMediaTrackInfo_Value(tr, "D_VOL");
bool sel = IsTrackSelected(tr);
bool mute = GetMediaTrackInfo_Value(tr, "B_MUTE") != 0.0;
int solo = (int)GetMediaTrackInfo_Value(tr, "I_SOLO");
double pan = GetMediaTrackInfo_Value(tr, "D_PAN");
int val14 = ReaperVolToHui14(vol);
lastSlaveVal_[slot] = val14;
SendFaderSlot(slot, val14);
SendPanSlot(slot, pan);
SendLedSlot(slot, 0x01, sel);
SendLedSlot(slot, 0x02, mute);
SendLedSlot(slot, 0x03, solo != 0);
} else {
lastSlaveVal_[slot] = 0;
SendFaderSlot(slot, 0);
SendPanSlot(slot, 0.0);
SendLedSlot(slot, 0x01, false);
SendLedSlot(slot, 0x02, false);
SendLedSlot(slot, 0x03, false);
}
} else {
int mode = (slot == 14) ? g_Fader15Mode : g_Fader16Mode;
SyncSpecialFaderSlot(slot, mode);
}
}
}
IncomingEventQueue inQueue_;
YamahaHuiBank bank1_;
YamahaHuiBank bank2_;
int bankOffset_;
DWORD lastPingTick_;
DWORD ignoreFaderUntilTick_;
DwordList ignoreSlotUntilTick_;
IntList lastSlaveVal_;
IntList needConfirmEcho_;
DwordList lastMoveTick_;
int activeMasterSlot_;
ReaProject* lastProj_;
int lastVisibleCount_;
bool needFullSync_;
bool needColorRefresh_;
bool inUiRefresh_;
    std::vector<DwordList> btnPressTick_;
    std::vector<IntList> btnIsDown_;
    std::vector<IntList> btnHoldFired_;
    std::vector<DwordList> btnLastTapTick_;
    IntList btnPrevSelState_;
};
#define IDC_CHK_ENABLE    1001
#define IDC_BTN_RESET     1002
#define IDC_CMB_PORTS     1003
#define IDC_CHK_LINK_SEL  1004
#define IDC_CMB_LINKMODE  1005
#define IDC_BTN_SAVE_PRE  1006
#define IDC_BTN_LOAD_PRE  1007
#define IDC_CMB_BANKSTEP  1008
#define IDC_BTN_MAP_OPEN  1009
#define IDC_BTN_COLOR_0   2000
#define IDC_MAP_CHK_HOLD  3001
#define IDC_MAP_BTN_RESET 3002
#define IDC_MAP_BTN_OK    3003
#define IDC_MAP_CH_0      3100
#define IDC_MAP_ACT_0     3200
static HINSTANCE g_hInst = nullptr;
static bool g_ConfigRunning = false;
static bool g_MapDialogRunning = false;
static void PopulateActionComboForColumn(HWND hActCmb, int colIdx, int selectedActionId) {
SendMessageA(hActCmb, CB_RESETCONTENT, 0, 0);
bool isHoldCol = (colIdx >= 3);
int selectIndex = 0;
int addedCount = 0;
for (int i = 0; i < g_AllActionsCount; ++i) {
const ActionItem& item = g_AllActions[i];
if (item.id != ACT_NONE && g_GlobalOnHoldOnly) {
if (!isHoldCol && item.isGlobal) continue;
if (isHoldCol && !item.isGlobal) continue;
}
SendMessageA(hActCmb, CB_ADDSTRING, 0, (LPARAM)item.name);
SendMessageA(hActCmb, CB_SETITEMDATA, addedCount, (LPARAM)item.id);
if (item.id == selectedActionId) {
selectIndex = addedCount;
}
addedCount++;
}
SendMessageA(hActCmb, CB_SETCURSEL, selectIndex, 0);
}
static int GetUniformColumnAction(int col) {
int first = g_BtnMap[col][1 - 1];
for (int ch = 1; ch < 16; ++ch) {
if (g_BtnMap[col][ch] != first) return -1;
}
return first;
}
static void RefreshSingleColumnActionCombo(HWND hwnd, int col) {
HWND hCh = GetDlgItem(hwnd, IDC_MAP_CH_0 + col);
HWND hAct = GetDlgItem(hwnd, IDC_MAP_ACT_0 + col);
int chSel = (int)SendMessageA(hCh, CB_GETCURSEL, 0, 0);
if (chSel == 0) {
int uniformAct = GetUniformColumnAction(col);
if (uniformAct == -1) {
PopulateActionComboForColumn(hAct, col, ACT_NONE);
SendMessageA(hAct, CB_INSERTSTRING, 1 - 1, (LPARAM)"   ");
SendMessageA(hAct, CB_SETITEMDATA, 1 - 1, (LPARAM)-1);
SendMessageA(hAct, CB_SETCURSEL, 1 - 1, 0);
return;
}
PopulateActionComboForColumn(hAct, col, uniformAct);
} else if (chSel >= 1 && chSel <= 16) {
PopulateActionComboForColumn(hAct, col, g_BtnMap[col][chSel - 1]);
}
}
static void RefreshAllMapCombos(HWND hwnd) {
for (int col = 0; col < 6; ++col) {
RefreshSingleColumnActionCombo(hwnd, col);
}
}
static LRESULT CALLBACK ButtonMapWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
switch (msg) {
case WM_CREATE: {
HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
HWND hChkHold = CreateWindowA("BUTTON", "Global actions on Hold only",
WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
16, 14, 340, 22, hwnd, (HMENU)IDC_MAP_CHK_HOLD, g_hInst, nullptr);
SendMessage(hChkHold, WM_SETFONT, (WPARAM)hFont, TRUE);
SendMessage(hChkHold, BM_SETCHECK, g_GlobalOnHoldOnly ? BST_CHECKED : BST_UNCHECKED, 0);
const char* colTitles[3 + 3] = {
"SEL (Double-Tap)",
"SOLO (Double-Tap)",
"ON / MUTE (Double-Tap)",
"SEL (Hold)",
"SOLO (Hold)",
"ON / MUTE (Hold)"
};
for (int col = 0; col < 6; ++col) {
int y = 46 + col * 34;
HWND hLbl = CreateWindowA("STATIC", colTitles[col],
WS_CHILD | WS_VISIBLE,
16, y + 4, 150, 20, hwnd, nullptr, g_hInst, nullptr);
SendMessage(hLbl, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hCh = CreateWindowA("COMBOBOX", "",
WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
172, y, 108, 220, hwnd, (HMENU)(UINT_PTR)(IDC_MAP_CH_0 + col), g_hInst, nullptr);
SendMessage(hCh, WM_SETFONT, (WPARAM)hFont, TRUE);
SendMessageA(hCh, CB_ADDSTRING, 0, (LPARAM)"All (1 - 16)");
for (int ch = 1; ch <= 16; ++ch) {
std::string chLabel = "Channel " + std::to_string(ch);
SendMessageA(hCh, CB_ADDSTRING, 0, (LPARAM)chLabel.c_str());
}
SendMessageA(hCh, CB_SETCURSEL, 1 - 1, 0);
HWND hAct = CreateWindowA("COMBOBOX", "",
WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
288, y, 256, 260, hwnd, (HMENU)(UINT_PTR)(IDC_MAP_ACT_0 + col), g_hInst, nullptr);
SendMessage(hAct, WM_SETFONT, (WPARAM)hFont, TRUE);
}
RefreshAllMapCombos(hwnd);
HWND hReset = CreateWindowA("BUTTON", "Clear All Mappings",
WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
16, 262, 160, 28, hwnd, (HMENU)IDC_MAP_BTN_RESET, g_hInst, nullptr);
SendMessage(hReset, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hOk = CreateWindowA("BUTTON", "Done",
WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
424, 262, 120, 28, hwnd, (HMENU)IDC_MAP_BTN_OK, g_hInst, nullptr);
SendMessage(hOk, WM_SETFONT, (WPARAM)hFont, TRUE);
return 0;
}
case WM_COMMAND: {
int id = LOWORD(wParam);
int code = HIWORD(wParam);
if (id == IDC_MAP_CHK_HOLD) {
g_GlobalOnHoldOnly = (IsDlgButtonChecked(hwnd, IDC_MAP_CHK_HOLD) == BST_CHECKED);
RefreshAllMapCombos(hwnd);
SavePluginSettings(false);
} else if (id >= IDC_MAP_CH_0 && id < IDC_MAP_CH_0 + 6 && code == CBN_SELCHANGE) {
int col = id - IDC_MAP_CH_0;
RefreshSingleColumnActionCombo(hwnd, col);
} else if (id >= IDC_MAP_ACT_0 && id < IDC_MAP_ACT_0 + 6 && code == CBN_SELCHANGE) {
int col = id - IDC_MAP_ACT_0;
HWND hCh = GetDlgItem(hwnd, IDC_MAP_CH_0 + col);
HWND hAct = GetDlgItem(hwnd, id);
int chSel = (int)SendMessageA(hCh, CB_GETCURSEL, 0, 0);
int actSel = (int)SendMessageA(hAct, CB_GETCURSEL, 0, 0);
int actionId = (int)SendMessageA(hAct, CB_GETITEMDATA, actSel, 0);
if (actionId >= 0) {
if (chSel == 0) {
for (int ch = 0; ch < 16; ++ch) g_BtnMap[col][ch] = actionId;
RefreshSingleColumnActionCombo(hwnd, col);
} else if (chSel >= 1 && chSel <= 16) {
g_BtnMap[col][chSel - 1] = actionId;
}
SavePluginSettings(false);
}
} else if (id == IDC_MAP_BTN_RESET) {
ResetDefaultButtonMap();
RefreshAllMapCombos(hwnd);
SavePluginSettings(false);
} else if (id == IDC_MAP_BTN_OK || id == IDOK || id == IDCANCEL) {
SavePluginSettings(false);
HWND hOwner = GetWindow(hwnd, GW_OWNER);
if (hOwner) EnableWindow(hOwner, TRUE);
DestroyWindow(hwnd);
}
return 0;
}
case WM_CLOSE: {
SavePluginSettings(false);
HWND hOwner = GetWindow(hwnd, GW_OWNER);
if (hOwner) EnableWindow(hOwner, TRUE);
DestroyWindow(hwnd);
return 0;
}
case WM_DESTROY:
g_MapDialogRunning = false;
return 0;
}
return DefWindowProcA(hwnd, msg, wParam, lParam);
}
static void OpenButtonMapModal(HWND parent) {
WNDCLASSA wc = { 0 };
wc.lpfnWndProc = ButtonMapWndProc;
wc.hInstance = g_hInst;
wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
wc.lpszClassName = "Yamaha01V96iBtnMapWnd";
RegisterClassA(&wc);
RECT rcParent;
GetWindowRect(parent, &rcParent);
int w = 568, h = 338;
int x = rcParent.left + ((rcParent.right - rcParent.left) - w) / 2;
int y = rcParent.top + ((rcParent.bottom - rcParent.top) - h) / 2;
HWND hDlg = CreateWindowExA(WS_EX_DLGMODALFRAME, "Yamaha01V96iBtnMapWnd",
"Channel Buttons Mapping (Double-Tap & Hold)",
WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
x, y, w, h, parent, nullptr, g_hInst, nullptr);
EnableWindow(parent, FALSE);
g_MapDialogRunning = true;
MSG msg;
while (g_MapDialogRunning && GetMessage(&msg, nullptr, 0, 0)) {
if (!IsDialogMessage(hDlg, &msg)) {
TranslateMessage(&msg);
DispatchMessage(&msg);
}
}
EnableWindow(parent, TRUE);
SetForegroundWindow(parent);
}
static void ReadBankStepFromControl(HWND hwnd) {
HWND hCmbStep = GetDlgItem(hwnd, IDC_CMB_BANKSTEP);
if (!hCmbStep) return;
char buf[30 + 2] = { 0 };
GetWindowTextA(hCmbStep, buf, sizeof(buf));
int val = atoi(buf);
if (val >= 1 && val <= 16) {
g_BankStep = val;
}
}
static LRESULT CALLBACK ConfigWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
switch (msg) {
case WM_CREATE: {
LoadPluginSettings();
HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
HWND hLbl = CreateWindowA("STATIC", "HUI MIDI Ports Pair:",
WS_CHILD | WS_VISIBLE,
16, 17, 130, 20, hwnd, nullptr, g_hInst, nullptr);
SendMessage(hLbl, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hCmb = CreateWindowA("COMBOBOX", "",
WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
150, 13, 304, 140, hwnd, (HMENU)IDC_CMB_PORTS, g_hInst, nullptr);
SendMessage(hCmb, WM_SETFONT, (WPARAM)hFont, TRUE);
SendMessageA(hCmb, CB_ADDSTRING, 0, (LPARAM)"Ports 1 & 2 (Yamaha 01V96i-1 / -2)");
SendMessageA(hCmb, CB_ADDSTRING, 0, (LPARAM)"Ports 3 & 4 (Yamaha 01V96i-3 / -4)");
SendMessageA(hCmb, CB_ADDSTRING, 0, (LPARAM)"Ports 5 & 6 (Yamaha 01V96i-5 / -6)");
SendMessageA(hCmb, CB_ADDSTRING, 0, (LPARAM)"Ports 7 & 8 (Yamaha 01V96i-7 / -8)");
SendMessageA(hCmb, CB_SETCURSEL, g_PortPairIndex, 0);
HWND hChkLink = CreateWindowA("BUTTON", "Link volume of selected tracks",
WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
16, 44, 215, 22, hwnd, (HMENU)IDC_CHK_LINK_SEL, g_hInst, nullptr);
SendMessage(hChkLink, WM_SETFONT, (WPARAM)hFont, TRUE);
SendMessage(hChkLink, BM_SETCHECK, g_LinkSelectedVolume ? BST_CHECKED : BST_UNCHECKED, 0);
HWND hCmbMode = CreateWindowA("COMBOBOX", "",
WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
238, 42, 216, 100, hwnd, (HMENU)IDC_CMB_LINKMODE, g_hInst, nullptr);
SendMessage(hCmbMode, WM_SETFONT, (WPARAM)hFont, TRUE);
SendMessageA(hCmbMode, CB_ADDSTRING, 0, (LPARAM)"Motor Saving (Safe)");
SendMessageA(hCmbMode, CB_ADDSTRING, 0, (LPARAM)"Real-time (Follow)");
SendMessageA(hCmbMode, CB_SETCURSEL, g_LinkModeIndex, 0);
EnableWindow(hCmbMode, g_LinkSelectedVolume ? TRUE : FALSE);
HWND hLblStep = CreateWindowA("STATIC", "Bank +/- shift step (1 - 16 channels):",
WS_CHILD | WS_VISIBLE,
16, 74, 215, 20, hwnd, nullptr, g_hInst, nullptr);
SendMessage(hLblStep, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hCmbStep = CreateWindowA("COMBOBOX", "",
WS_CHILD | WS_VISIBLE | CBS_DROPDOWN | WS_VSCROLL,
238, 70, 216, 140, hwnd, (HMENU)IDC_CMB_BANKSTEP, g_hInst, nullptr);
SendMessage(hCmbStep, WM_SETFONT, (WPARAM)hFont, TRUE);
SendMessageA(hCmbStep, CB_LIMITTEXT, 2, 0);
SendMessageA(hCmbStep, CB_ADDSTRING, 0, (LPARAM)"16");
SendMessageA(hCmbStep, CB_ADDSTRING, 0, (LPARAM)"15");
SendMessageA(hCmbStep, CB_ADDSTRING, 0, (LPARAM)"14");
SendMessageA(hCmbStep, CB_ADDSTRING, 0, (LPARAM)"8");
SendMessageA(hCmbStep, CB_ADDSTRING, 0, (LPARAM)"4");
SendMessageA(hCmbStep, CB_ADDSTRING, 0, (LPARAM)"1");
std::string curStepStr = std::to_string(ClampBankStep(g_BankStep));
SetWindowTextA(hCmbStep, curStepStr.c_str());
HWND hBtnMap = CreateWindowA("BUTTON", "Configure SEL / SOLO / ON Actions (Double-Tap & Hold)...",
WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
16, 102, 438, 28, hwnd, (HMENU)IDC_BTN_MAP_OPEN, g_hInst, nullptr);
SendMessage(hBtnMap, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hChk = CreateWindowA("BUTTON", "Enable active bank coloring",
WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX,
16, 138, 420, 22, hwnd, (HMENU)IDC_CHK_ENABLE, g_hInst, nullptr);
SendMessage(hChk, WM_SETFONT, (WPARAM)hFont, TRUE);
SendMessage(hChk, BM_SETCHECK, g_EnableColoring ? BST_CHECKED : BST_UNCHECKED, 0);
for (int i = 0; i < 16; ++i) {
int col = i % 4;
int row = i / 4;
int x = 16 + col * 112;
int y = 168 + row * 42;
HWND hBtn = CreateWindowA("BUTTON", "",
WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
x, y, 102, 32, hwnd, (HMENU)(UINT_PTR)(IDC_BTN_COLOR_0 + i), g_hInst, nullptr);
SendMessage(hBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
}
HWND hSavePre = CreateWindowA("BUTTON", "Save Preset...",
WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
16, 346, 102, 28, hwnd, (HMENU)IDC_BTN_SAVE_PRE, g_hInst, nullptr);
SendMessage(hSavePre, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hLoadPre = CreateWindowA("BUTTON", "Load Preset...",
WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
124, 346, 102, 28, hwnd, (HMENU)IDC_BTN_LOAD_PRE, g_hInst, nullptr);
SendMessage(hLoadPre, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hReset = CreateWindowA("BUTTON", "Reset Colors",
WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
232, 346, 102, 28, hwnd, (HMENU)IDC_BTN_RESET, g_hInst, nullptr);
SendMessage(hReset, WM_SETFONT, (WPARAM)hFont, TRUE);
HWND hClose = CreateWindowA("BUTTON", "Save & Close",
WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
342, 346, 112, 28, hwnd, (HMENU)IDOK, g_hInst, nullptr);
SendMessage(hClose, WM_SETFONT, (WPARAM)hFont, TRUE);
return 0;
}
case WM_DRAWITEM: {
LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
if (dis->CtlID >= IDC_BTN_COLOR_0 && dis->CtlID < IDC_BTN_COLOR_0 + 16) {
int idx = dis->CtlID - IDC_BTN_COLOR_0;
COLORREF bg = g_ChannelColors[idx];
HBRUSH hBrush = CreateSolidBrush(bg);
FillRect(dis->hDC, &dis->rcItem, hBrush);
DeleteObject(hBrush);
FrameRect(dis->hDC, &dis->rcItem, (HBRUSH)GetStockObject(BLACK_BRUSH));
int lum = (GetRValue(bg) * 299 + GetGValue(bg) * 587 + GetBValue(bg) * 114) / 1000;
SetTextColor(dis->hDC, lum > 135 ? RGB(15, 15, 15) : RGB(245, 245, 245));
SetBkMode(dis->hDC, TRANSPARENT);
std::string label = "Fader " + std::to_string(idx + 1);
DrawTextA(dis->hDC, label.c_str(), -1, &dis->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
return TRUE;
}
break;
}
case WM_COMMAND: {
int id = LOWORD(wParam);
int code = HIWORD(wParam);
if (id == IDC_CMB_PORTS && code == CBN_SELCHANGE) {
int sel = (int)SendMessageA(GetDlgItem(hwnd, IDC_CMB_PORTS), CB_GETCURSEL, 0, 0);
if (sel >= 0 && sel <= 3 && sel != g_PortPairIndex) {
g_PortPairIndex = sel;
SavePluginSettings(true);
}
} else if (id == IDC_CHK_LINK_SEL) {
g_LinkSelectedVolume = (IsDlgButtonChecked(hwnd, IDC_CHK_LINK_SEL) == BST_CHECKED);
EnableWindow(GetDlgItem(hwnd, IDC_CMB_LINKMODE), g_LinkSelectedVolume ? TRUE : FALSE);
SavePluginSettings(false);
} else if (id == IDC_CMB_LINKMODE && code == CBN_SELCHANGE) {
int sel = (int)SendMessageA(GetDlgItem(hwnd, IDC_CMB_LINKMODE), CB_GETCURSEL, 0, 0);
if (sel == 0 || sel == 1) {
g_LinkModeIndex = sel;
SavePluginSettings(false);
}
} else if (id == IDC_CMB_BANKSTEP && (code == CBN_SELCHANGE || code == CBN_EDITCHANGE)) {
if (code == CBN_SELCHANGE) {
int sel = (int)SendMessageA(GetDlgItem(hwnd, IDC_CMB_BANKSTEP), CB_GETCURSEL, 0, 0);
char itemBuf[30 + 2] = { 0 };
SendMessageA(GetDlgItem(hwnd, IDC_CMB_BANKSTEP), CB_GETLBTEXT, sel, (LPARAM)itemBuf);
int val = atoi(itemBuf);
if (val >= 1 && val <= 16) g_BankStep = val;
} else {
ReadBankStepFromControl(hwnd);
}
SavePluginSettings(false);
} else if (id == IDC_BTN_MAP_OPEN) {
OpenButtonMapModal(hwnd);
} else if (id == IDC_CHK_ENABLE) {
g_EnableColoring = (IsDlgButtonChecked(hwnd, IDC_CHK_ENABLE) == BST_CHECKED);
SavePluginSettings(false);
} else if (id == IDC_BTN_SAVE_PRE) {
SaveColorPresetToFile(hwnd);
} else if (id == IDC_BTN_LOAD_PRE) {
if (LoadColorPresetFromFile(hwnd)) {
SavePluginSettings(false);
InvalidateRect(hwnd, nullptr, TRUE);
}
} else if (id == IDC_BTN_RESET) {
ResetDefaultColors();
SavePluginSettings(false);
InvalidateRect(hwnd, nullptr, TRUE);
} else if (id >= IDC_BTN_COLOR_0 && id < IDC_BTN_COLOR_0 + 16) {
int idx = id - IDC_BTN_COLOR_0;
CHOOSECOLORA cc;
ZeroMemory(&cc, sizeof(cc));
cc.lStructSize = sizeof(cc);
cc.hwndOwner = hwnd;
cc.lpCustColors = g_CustomColors;
cc.rgbResult = g_ChannelColors[idx];
cc.Flags = CC_FULLOPEN | CC_RGBINIT;
if (ChooseColorA(&cc)) {
g_ChannelColors[idx] = cc.rgbResult;
SavePluginSettings(false);
InvalidateRect(GetDlgItem(hwnd, id), nullptr, TRUE);
}
} else if (id == IDOK || id == IDCANCEL) {
ReadBankStepFromControl(hwnd);
SavePluginSettings(false);
HWND hOwner = GetWindow(hwnd, GW_OWNER);
if (hOwner) EnableWindow(hOwner, TRUE);
DestroyWindow(hwnd);
}
return 0;
}
case WM_CLOSE: {
ReadBankStepFromControl(hwnd);
SavePluginSettings(false);
HWND hOwner = GetWindow(hwnd, GW_OWNER);
if (hOwner) EnableWindow(hOwner, TRUE);
DestroyWindow(hwnd);
return 0;
}
case WM_DESTROY:
g_ConfigRunning = false;
return 0;
}
return DefWindowProcA(hwnd, msg, wParam, lParam);
}
static HWND ShowConfigDialog(const char* type_string, HWND parent, const char* initConfigString) {
WNDCLASSA wc = { 0 };
wc.lpfnWndProc = ConfigWndProc;
wc.hInstance = g_hInst;
wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
wc.lpszClassName = "Yamaha01V96iConfigWnd";
RegisterClassA(&wc);
RECT rcParent;
GetWindowRect(parent, &rcParent);
int w = 480, h = 426;
int x = rcParent.left + ((rcParent.right - rcParent.left) - w) / 2;
int y = rcParent.top + ((rcParent.bottom - rcParent.top) - h) / 2;
HWND hDlg = CreateWindowExA(WS_EX_DLGMODALFRAME, "Yamaha01V96iConfigWnd",
"Yamaha 01V96i / 01V96 - Native Control Settings",
WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
x, y, w, h, parent, nullptr, g_hInst, nullptr);
EnableWindow(parent, FALSE);
g_ConfigRunning = true;
MSG msg;
while (g_ConfigRunning && GetMessage(&msg, nullptr, 0, 0)) {
if (!IsDialogMessage(hDlg, &msg)) {
TranslateMessage(&msg);
DispatchMessage(&msg);
}
}
EnableWindow(parent, TRUE);
SetForegroundWindow(parent);
return nullptr;
}
static IReaperControlSurface* CreateSurface(const char* type_string, const char* configString, int* errStats) {
return new Yamaha01V96iSurface();
}
static reaper_csurf_reg_t csurf_reg = {
"YAMAHA_01V96I_NATIVE",
"Yamaha 01V96i / 01V96 (16-Ch Native HUI + RGB)",
CreateSurface,
ShowConfigDialog
};
extern "C" {
REAPER_PLUGIN_DLL_EXPORT int REAPER_PLUGIN_ENTRYPOINT(REAPER_PLUGIN_HINSTANCE hInstance, reaper_plugin_info_t* rec) {
g_hInst = hInstance;
if (!rec) return 0;
if (rec->caller_version != REAPER_PLUGIN_VERSION) return 0;
if (REAPERAPI_LoadAPI(rec->GetFunc) > 0) return 0;
rec->Register("csurf", &csurf_reg);
return 1;
}
}