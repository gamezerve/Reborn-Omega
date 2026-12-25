/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// FILE: OptionsMenu.cpp //////////////////////////////////////////////////////////////////////////
// Author: Colin Day, October 2001
// Description: options menu window callbacks
///////////////////////////////////////////////////////////////////////////////////////////////////

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine
#include "Common/CustomControlBar.h" // Reborn: Select fixed built-in control bar layouts.

#include "gamespy/ghttp/ghttp.h"

#include "BuildVersion.h" // Reborn

#include "Common/AudioAffect.h"
#include "Common/AudioSettings.h"
#include "Common/GameAudio.h"
#include "Common/GameEngine.h"
#include "Common/FramePacer.h"
#include "Common/GameLOD.h"
#include "Common/OptionPreferences.h"
#include "Common/PlayerTemplate.h" // Reborn
#include "Common/RebornOmegaPreferences.h"
#include "Common/LocalFileSystem.h" // Reborn: Enumerate installed local ZIP package choices.
#include <vector> // Reborn: Keep package paths separate from displayed filenames.
#include "Common/Recorder.h"
#include "Common/Registry.h"
#include "Common/version.h"

#include "GameClient/ClientInstance.h"
#include "GameClient/ControlBar.h"
#include "GameClient/GameClient.h"
#include "GameClient/InGameUI.h"
#include "GameClient/LookAtXlat.h"
#include "GameClient/WindowLayout.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetCheckBox.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GadgetTextEntry.h"
#include "GameClient/GadgetComboBox.h"
#include "GameClient/GadgetListBox.h" // Reborn: Restore actual IP captions from untouched list entries.
#include "GameClient/GadgetRadioButton.h"
#include "GameClient/GadgetSlider.h"
#include "GameClient/GameWindowTransitions.h"
#include "GameClient/HeaderTemplate.h"
#include "GameClient/Shell.h"
#include "GameClient/KeyDefs.h"
#include "GameClient/RebornOmegaUpdater.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Mouse.h"
#include "GameClient/GameText.h"
#include "GameClient/Display.h"
#include "GameClient/IMEManager.h"
#include "GameClient/ShellHooks.h"
#include "GameClient/GUICallbacks.h"
#include "GameClient/GlobalLanguage.h"
#include "GameNetwork/FirewallHelper.h"
#include "GameNetwork/IPEnumeration.h"
#include "GameNetwork/GameSpyOverlay.h"
#include "GameNetwork/GameSpy/PeerDefs.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/ScriptEngine.h"
#include "WWDownload/Registry.h"
#include "GameClient/MessageBox.h"
#include "GameClient/CampaignManager.h"

#include "WW3D2/ww3d.h"
#include "WW3D2/texturefilter.h"
#include <Utility/algorithm_adapter.h>

#include <Utility/algorithm_adapter.h>

// This is for non-RC builds only!!!
#define VERBOSE_VERSION L"Release"



static NameKeyType		comboBoxOnlineIPID	= NAMEKEY_INVALID;
static GameWindow *		comboBoxOnlineIP		= nullptr;

static NameKeyType		comboBoxLANIPID	= NAMEKEY_INVALID;
static GameWindow *		comboBoxLANIP		= nullptr;

static NameKeyType    comboBoxAntiAliasingID   = NAMEKEY_INVALID;
static GameWindow *   comboBoxAntiAliasing     = nullptr;

static NameKeyType    comboBoxResolutionID      = NAMEKEY_INVALID;
static GameWindow *   comboBoxResolution       = nullptr;

static NameKeyType    comboBoxDetailID      = NAMEKEY_INVALID;
static GameWindow *   comboBoxDetail        = nullptr;

static NameKeyType		checkAlternateMouseID	= NAMEKEY_INVALID;
static GameWindow *		checkAlternateMouse		= nullptr;

static NameKeyType		checkRetaliationID	= NAMEKEY_INVALID;
static GameWindow *		checkRetaliation		= nullptr;

static NameKeyType		checkMaxCameraHeightID = NAMEKEY_INVALID;
static GameWindow* checkMaxCameraHeight = nullptr;

static NameKeyType checkZoomFactorID = NAMEKEY_INVALID;
static GameWindow* checkZoomFactor = nullptr;

static NameKeyType		textEntryMaxCameraHeightID = NAMEKEY_INVALID;
static GameWindow* textEntryMaxCameraHeight = nullptr;

static NameKeyType		checkDoubleClickAttackMoveID	= NAMEKEY_INVALID;
static GameWindow *		checkDoubleClickAttackMove		= nullptr;

static NameKeyType		sliderScrollSpeedID	= NAMEKEY_INVALID;
static GameWindow *		sliderScrollSpeed		= nullptr;

static NameKeyType    checkLanguageFilterID = NAMEKEY_INVALID;
static GameWindow *   checkLanguageFilter   = nullptr;

static NameKeyType		checkUseCameraID		= NAMEKEY_INVALID;
static GameWindow *		checkUseCamera			= nullptr;

static NameKeyType		checkSaveCameraID		= NAMEKEY_INVALID;
static GameWindow *		checkSaveCamera			= nullptr;

static NameKeyType		checkDrawAnchorID		= NAMEKEY_INVALID;
static GameWindow *		checkDrawAnchor			= nullptr;

static NameKeyType		checkMoveAnchorID		= NAMEKEY_INVALID;
static GameWindow *		checkMoveAnchor			= nullptr;

static NameKeyType		buttonFirewallRefreshID	= NAMEKEY_INVALID;
static GameWindow *		buttonFirewallRefresh		= nullptr;
//
//static NameKeyType    checkAudioHardwareID = NAMEKEY_INVALID;
//static GameWindow *   checkAudioHardware   = nullptr;
//
//static NameKeyType    checkAudioSurroundID = NAMEKEY_INVALID;
//static GameWindow *   checkAudioSurround   = nullptr;
////volume controls
//
static NameKeyType    sliderMusicVolumeID = NAMEKEY_INVALID;
static GameWindow *   sliderMusicVolume   = nullptr;

static NameKeyType    sliderSFXVolumeID = NAMEKEY_INVALID;
static GameWindow *   sliderSFXVolume   = nullptr;

static NameKeyType    sliderVoiceVolumeID = NAMEKEY_INVALID;
static GameWindow *   sliderVoiceVolume   = nullptr;

static NameKeyType    sliderGammaID = NAMEKEY_INVALID;
static GameWindow *   sliderGamma = nullptr;

//Advanced Options Screen
static NameKeyType    WinAdvancedDisplayID      = NAMEKEY_INVALID;
static GameWindow *   WinAdvancedDisplay				= nullptr;

static NameKeyType    ButtonAdvancedAcceptID      = NAMEKEY_INVALID;
static GameWindow *   ButtonAdvancedAccept				= nullptr;

static NameKeyType    ButtonAdvancedCancelID      = NAMEKEY_INVALID;
static GameWindow *   ButtonAdvancedCancel				= nullptr;

static NameKeyType WinAdvancedSettingsID = NAMEKEY_INVALID;
static GameWindow* WinAdvancedSettings = nullptr;
static NameKeyType ButtonAdvancedSettingsDefaultsID = NAMEKEY_INVALID;
static NameKeyType ButtonAdvancedSettingsAcceptID = NAMEKEY_INVALID;
static NameKeyType ButtonAdvancedSettingsBackID = NAMEKEY_INVALID;
static NameKeyType checkCampaignGameplay60FpsID = NAMEKEY_INVALID;
static GameWindow* checkCampaignGameplay60Fps = nullptr;
static NameKeyType checkCampaignCinematic60FpsID = NAMEKEY_INVALID;
static GameWindow* checkCampaignCinematic60Fps = nullptr;
static NameKeyType checkSkirmish60FpsID = NAMEKEY_INVALID;
static GameWindow* checkSkirmish60Fps = nullptr;
static NameKeyType checkChallenge60FpsID = NAMEKEY_INVALID;
static GameWindow* checkChallenge60Fps = nullptr;
static NameKeyType checkShellMap60FpsID = NAMEKEY_INVALID;
static GameWindow* checkShellMap60Fps = nullptr;
static NameKeyType comboBoxLayoutThemeID = NAMEKEY_INVALID; // Reborn: Store the future menu layout theme preference in Advanced Settings.
static GameWindow* comboBoxLayoutTheme = nullptr;
// Reborn: Keep the custom control bar toggle independent of the menu layout theme.
static NameKeyType checkUseCustomControlBarID = NAMEKEY_INVALID;
static GameWindow* checkUseCustomControlBar = nullptr;
static Bool advancedSettingsOriginalUseCustomControlBar = FALSE;
// Reborn: Apply built-in bar changes after the Advanced Settings input callback returns.
static Bool s_customControlBarRefreshPending = FALSE;
static Bool s_pendingCustomControlBarEnabled = FALSE;
static NameKeyType checkShowCommunicatorButtonID = NAMEKEY_INVALID;
static GameWindow* checkShowCommunicatorButton = nullptr;
// Reborn: Store the accessibility preference without changing command button rendering.
static NameKeyType checkShowShortcutsOnButtonsID = NAMEKEY_INVALID;
static GameWindow* checkShowShortcutsOnButtons = nullptr;
// Reborn: Persist and restore the legacy infantry toggle without changing textures until Accept.
static NameKeyType checkLegacyInfantryTexturesID = NAMEKEY_INVALID;
static GameWindow* checkLegacyInfantryTextures = nullptr;
// Reborn: The two HUD checkboxes share the active options layout and commit together on Accept.
static GameWindow* checkShowHudClocks = nullptr;
static GameWindow* checkShowHudPerformance = nullptr;
static Bool advancedSettingsOriginalLegacyInfantryTextures = FALSE;
static Bool advancedSettingsOriginalZoomFactor = FALSE;
static Bool advancedSettingsOriginalAutomaticUpdates = FALSE;
static Bool advancedSettingsOriginalShowCommunicatorButton = TRUE;
// Reborn: Keep the original shortcut preference so Back can discard unsaved changes.
static Bool advancedSettingsOriginalShowShortcutsOnButtons = FALSE;
static Bool advancedSettingsOriginalGameplay60Fps = FALSE;
static Bool advancedSettingsOriginalCinematic60Fps = FALSE;
static Bool advancedSettingsOriginalSkirmish60Fps = FALSE;
static Bool advancedSettingsOriginalChallenge60Fps = FALSE;
static Bool advancedSettingsOriginalShellMap60Fps = FALSE;
static Int advancedSettingsOriginalLayoutTheme = 0; // Reborn: Restore the unsaved layout theme selection when Advanced Settings is cancelled.

static NameKeyType    sliderTextureResolutionID = NAMEKEY_INVALID;
static GameWindow *   sliderTextureResolution = nullptr;

static NameKeyType    sliderParticleCapID = NAMEKEY_INVALID;
static GameWindow *   sliderParticleCap = nullptr;

static NameKeyType    check3DShadowsID = NAMEKEY_INVALID;
static GameWindow *   check3DShadows   = nullptr;

static NameKeyType    check2DShadowsID = NAMEKEY_INVALID;
static GameWindow *   check2DShadows   = nullptr;

static NameKeyType    checkCloudShadowsID = NAMEKEY_INVALID;
static GameWindow *   checkCloudShadows   = nullptr;

static NameKeyType    checkGroundLightingID = NAMEKEY_INVALID;
static GameWindow *   checkGroundLighting   = nullptr;

static NameKeyType    checkSmoothWaterID = NAMEKEY_INVALID;
static GameWindow *   checkSmoothWater   = nullptr;

static NameKeyType    checkBuildingOcclusionID = NAMEKEY_INVALID;
static GameWindow *   checkBuildingOcclusion   = nullptr;

static NameKeyType    checkPropsID = NAMEKEY_INVALID;
static GameWindow *   checkProps   = nullptr;

static NameKeyType    checkExtraAnimationsID = NAMEKEY_INVALID;
static GameWindow *   checkExtraAnimations   = nullptr;

static NameKeyType    checkNoDynamicLodID = NAMEKEY_INVALID;
static GameWindow *   checkNoDynamicLod   = nullptr;

static NameKeyType    checkUnlockFpsID = NAMEKEY_INVALID;
static GameWindow *   checkUnlockFps   = nullptr;

static NameKeyType    checkHeatEffectsID = NAMEKEY_INVALID;
static GameWindow *   checkHeatEffects   = nullptr;

static NameKeyType		checkAutomaticUpdateChecksID = NAMEKEY_INVALID;
static GameWindow *		checkAutomaticUpdateChecks   = nullptr;

static GameWindow *   s_rebornOmegaAutomaticUpdateCheckBox = nullptr;

static GameWindow*		s_rebornOmegaCheckingWindow = nullptr;
static GameWindow* s_rebornOmegaOldCheckingWindow = nullptr;
/*

static NameKeyType    radioHighID = NAMEKEY_INVALID;
static GameWindow *   radioHigh   = nullptr;
static NameKeyType    radioMediumID = NAMEKEY_INVALID;
static GameWindow *   radioMedium   = nullptr;
static NameKeyType    radioLowID = NAMEKEY_INVALID;
static GameWindow *   radioLow   = nullptr;

*/

DisplaySettings oldDispSettings, newDispSettings;
Bool dispChanged = FALSE;
extern Int timer;
extern void DoResolutionDialog();
static Bool ignoreSelected = FALSE;
WindowLayout *OptionsLayout = nullptr;

static OptionPreferences *pref = nullptr;

static Bool s_optionsMenuUsesRebornLayout = FALSE;
// Reborn: A visual-only rebuild must not emit a second Options-open/close pair to shell-map scripts.
static Bool s_optionsVisualRefreshInProgress = FALSE;

//-------------------------------------------------------------------------------------------------
/** Reborn: Preserve the logical Options session across visual rebuilding, including early returns. */
//-------------------------------------------------------------------------------------------------
class RebornOptionsVisualRefreshScope
{
	Bool m_previous;
public:
	//-------------------------------------------------------------------------------------------------
	/** Reborn: Suppress lifecycle signals for the duration of this visual-only refresh. */
	//-------------------------------------------------------------------------------------------------
	RebornOptionsVisualRefreshScope() : m_previous(s_optionsVisualRefreshInProgress)
	{
		s_optionsVisualRefreshInProgress = TRUE;
	}
	//-------------------------------------------------------------------------------------------------
	/** Reborn: Restore normal open/close signaling when every refresh exit path finishes. */
	//-------------------------------------------------------------------------------------------------
	~RebornOptionsVisualRefreshScope()
	{
		s_optionsVisualRefreshInProgress = m_previous;
	}
};

static Bool s_layoutThemeRefreshPending = FALSE; // Reborn: Defer layout destruction until after the Advanced Settings button callback returns.
static Bool s_pendingGeneralsLayout = FALSE; // Reborn: Preserve the concrete theme chosen for the deferred refresh.

static Bool s_rebornOmegaUpdateCheckIgnored = FALSE;

static Bool s_rebornOmegaDownloadTransitionPending = FALSE;

static Bool s_rebornOmegaConnectionErrorPending = FALSE;

static void RebornOmegaUpdateAccepted();

void SetOptionsMenuUsesRebornLayout(Bool useReborn)
{
	s_optionsMenuUsesRebornLayout = useReborn;
}

static const char* GetOptionsMenuLayoutPath()
{
	return s_optionsMenuUsesRebornLayout ? "Menus/OptionsMenuGen.wnd" : "Menus/OptionsMenu.wnd";
}

static const char* GetOptionsMenuWindowName()
{
	return s_optionsMenuUsesRebornLayout ? "OptionsMenuGen.wnd" : "OptionsMenu.wnd";
}

static const char* GetRebornOmegaMenusFadeTransitionGroup()
{
	// Reborn: Fade the concrete Options and Main Menu layouts so the updater never targets missing windows from the other theme.
	return s_optionsMenuUsesRebornLayout ? "RebornOmegaMenusFadeGen" : "RebornOmegaMenusFade";
}

static UnsignedInt lastOptionsMaxCameraHeightEditTime = 0;
static Int lastOptionsMaxCameraHeightValue = 310;
static Bool lastOptionsMaxCameraHeightWasEnabled = FALSE;

static NameKeyType GetOptionsMenuChildKey(const char* childName)
{
	AsciiString fullName;
	fullName.format("%s:%s", GetOptionsMenuWindowName(), childName);
	return TheNameKeyGenerator->nameToKey(fullName);
}


// Reborn: Hide only the collapsed IP text; real list entries and numeric IP item data stay intact.
static Bool s_optionsHideIP = TRUE;

//-------------------------------------------------------------------------------------------------
/** Reborn: Refresh IP captions and the privacy checkbox without changing the selected addresses. */
//-------------------------------------------------------------------------------------------------
static void RefreshOptionsIPVisibility()
{
    GameWindow* check = TheWindowManager->winGetWindowFromId(nullptr, GetOptionsMenuChildKey("CheckHideIP"));
    if (check)
    {
        // Reborn: SetChecked emits GBM_SELECTED; do not treat synchronization as another user click.
        const Bool wasIgnoringSelection = ignoreSelected;
        ignoreSelected = TRUE;
        GadgetCheckBoxSetChecked(check, s_optionsHideIP);
        ignoreSelected = wasIgnoringSelection;
    }

    GameWindow* combos[] = { comboBoxLANIP, comboBoxOnlineIP };
    for (GameWindow* combo : combos)
    {
        if (!combo)
            continue;
        Int index = -1;
        GadgetComboBoxGetSelectedPos(combo, &index);
        if (index < 0)
            continue;
        UnicodeString caption;
        if (s_optionsHideIP)
            caption.translate("**.**.*.*");
        else
        {
            Color color;
            caption = GadgetListBoxGetTextAndColor(GadgetComboBoxGetListBox(combo), &color, index);
        }
        GadgetComboBoxSetText(combo, caption);
    }
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Persist the privacy choice immediately, independently of Accept or Back. */
//-------------------------------------------------------------------------------------------------
static void SetOptionsHideIP(Bool hide)
{
    s_optionsHideIP = hide;
    UserPreferences preferences;
    LoadRebornOmegaPreferences(preferences);
    preferences["HideIP"] = hide ? "yes" : "no";
    WriteRebornOmegaPreferences(preferences);
    RefreshOptionsIPVisibility();
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Reveal selected IP addresses only after the user explicitly confirms. */
//-------------------------------------------------------------------------------------------------
static void ConfirmOptionsIPReveal()
{
    SetOptionsHideIP(FALSE);
}

static void setDefaults()
{
	constexpr const Bool ModifyDisplaySettings = FALSE;

	//-------------------------------------------------------------------------------------------------
	// provider type
//	GadgetCheckBoxSetChecked(checkAudioHardware, FALSE);

	//-------------------------------------------------------------------------------------------------
	// speaker type
//	GadgetCheckBoxSetChecked(checkAudioSurround, FALSE);

	//-------------------------------------------------------------------------------------------------
	// language filter
	GadgetCheckBoxSetChecked( checkLanguageFilter, TRUE );

	if constexpr (ModifyDisplaySettings)
	{
	//-------------------------------------------------------------------------------------------------
	// LOD
	if ((TheGameLogic->isInGame() == FALSE) || (TheGameLogic->isInShellGame() == TRUE))
	{
		GadgetComboBoxSetSelectedPos(comboBoxDetail, (Int)TheGameLODManager->getRecommendedStaticLODLevel());
	}

	//-------------------------------------------------------------------------------------------------
	// Resolution
	//Find index of 800x600 mode.
	if ((TheGameLogic->isInGame() == FALSE || TheGameLogic->isInShellGame() == TRUE) && !TheGameSpyInfo) {
		Int numResolutions = TheDisplay->getDisplayModeCount();
		Int defaultResIndex=0;
		for( Int i = 0; i < numResolutions; ++i )
		{	Int xres,yres,bitDepth;
			TheDisplay->getDisplayModeDescription(i,&xres,&yres,&bitDepth);
			if (xres == DEFAULT_DISPLAY_WIDTH && yres == DEFAULT_DISPLAY_HEIGHT)	//keep track of default mode in case we need it.
			{	defaultResIndex=i;
				break;
			}
		}
		GadgetComboBoxSetSelectedPos( comboBoxResolution, defaultResIndex );	//should be 800x600 (our lowest supported mode)
	}
	}

	//-------------------------------------------------------------------------------------------------
	// Mouse Mode
	GadgetCheckBoxSetChecked(checkAlternateMouse, FALSE);
	GadgetCheckBoxSetChecked(checkRetaliation, TRUE );
	GadgetCheckBoxSetChecked( checkDoubleClickAttackMove, FALSE );

	//-------------------------------------------------------------------------------------------------
//	// scroll speed val
	Int scrollPos = (Int)(TheGlobalData->m_keyboardDefaultScrollFactor*100.0f);
	GadgetSliderSetPosition( sliderScrollSpeed, scrollPos );


	Int valMin, valMax;

	//-------------------------------------------------------------------------------------------------
	// slider music volume
	GadgetSliderGetMinMax(sliderMusicVolume,&valMin, &valMax);
	GadgetSliderSetPosition(sliderMusicVolume,REAL_TO_INT(TheAudio->getAudioSettings()->m_defaultMusicVolume * 100.0f));

	//-------------------------------------------------------------------------------------------------
	// slider SFX volume
	GadgetSliderGetMinMax(sliderSFXVolume,&valMin, &valMax);
	Real maxVolume = std::max(TheAudio->getAudioSettings()->m_default3DSoundVolume, TheAudio->getAudioSettings()->m_defaultSoundVolume);
	GadgetSliderSetPosition( sliderSFXVolume, REAL_TO_INT( maxVolume * 100.0f ) );

	//-------------------------------------------------------------------------------------------------
	// slider Voice volume
	GadgetSliderGetMinMax(sliderVoiceVolume,&valMin, &valMax);
	GadgetSliderSetPosition(sliderVoiceVolume, REAL_TO_INT(TheAudio->getAudioSettings()->m_defaultSpeechVolume * 100.0f));

	//-------------------------------------------------------------------------------------------------
 	// slider Gamma
 	GadgetSliderGetMinMax(sliderGamma,&valMin, &valMax);
 	GadgetSliderSetPosition(sliderGamma, ((valMax - valMin) / 2 + valMin));

	if constexpr (ModifyDisplaySettings)
	{
	if ((TheGameLogic->isInGame() == FALSE) || (TheGameLogic->isInShellGame() == TRUE))
	{
		//-------------------------------------------------------------------------------------------------
		// Texture resolution slider
		//
		Int	txtFact=TheGameLODManager->getRecommendedTextureReduction();

		GadgetSliderSetPosition( sliderTextureResolution, 2-txtFact);

		//-------------------------------------------------------------------------------------------------
 		// 3D Shadows checkbox
		//
		GadgetCheckBoxSetChecked( check3DShadows, TheGlobalData->m_useShadowVolumes);

		//-------------------------------------------------------------------------------------------------
 		// 2D Shadows checkbox
		//
		GadgetCheckBoxSetChecked( check2DShadows, TheGlobalData->m_useShadowDecals);

		//-------------------------------------------------------------------------------------------------
 		// Cloud Shadows checkbox
		//
		GadgetCheckBoxSetChecked( checkCloudShadows, TheGlobalData->m_useCloudMap);

		//-------------------------------------------------------------------------------------------------
 		// Ground Lighting (lightmap) checkbox
		//
		GadgetCheckBoxSetChecked( checkGroundLighting, TheGlobalData->m_useLightMap);

		//-------------------------------------------------------------------------------------------------
 		// Smooth Water Border checkbox
		//
		GadgetCheckBoxSetChecked( checkSmoothWater, TheGlobalData->m_showSoftWaterEdge);

		//-------------------------------------------------------------------------------------------------
 		// Extra Animations (tree sway and buildups) checkbox
		//
		GadgetCheckBoxSetChecked( checkExtraAnimations, !TheGlobalData->m_useDrawModuleLOD);

		//-------------------------------------------------------------------------------------------------
 		// DisableDynamicLOD
		//
		GadgetCheckBoxSetChecked( checkNoDynamicLod, !TheGlobalData->m_enableDynamicLOD);

		//-------------------------------------------------------------------------------------------------
 		// Disable FPS Limit
		//
		GadgetCheckBoxSetChecked( checkUnlockFps, !TheGlobalData->m_useFpsLimit);

		//-------------------------------------------------------------------------------------------------
 		// Heat Effects
		//
		GadgetCheckBoxSetChecked( checkHeatEffects, TheGlobalData->m_useHeatEffects);

		//-------------------------------------------------------------------------------------------------
 		// Building Occlusion checkbox
		//
		GadgetCheckBoxSetChecked( checkBuildingOcclusion, TheGlobalData->m_enableBehindBuildingMarkers);

		//-------------------------------------------------------------------------------------------------
 		// Particle Cap slider
		//
		GadgetSliderSetPosition( sliderParticleCap, TheGlobalData->m_maxParticleCount);

		//-------------------------------------------------------------------------------------------------
 		// Trees and Shrubs
		//
		GadgetCheckBoxSetChecked( checkProps, TheGlobalData->m_useTrees);
	}
	}
}

static void clampOptionsMaxCameraHeightText()
{
	if (!textEntryMaxCameraHeight)
		return;

	UnicodeString uStr = GadgetTextEntryGetText(textEntryMaxCameraHeight);
	AsciiString aStr;
	aStr.translate(uStr);

	if (aStr.getLength() < 3)
		return;

	Int value = atoi(aStr.str());
	value = std::clamp(value, 310, 750);

	uStr.format(L"%d", value);
	GadgetTextEntrySetText(textEntryMaxCameraHeight, uStr);
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Populate and select the saved future menu layout theme preference. */
//-------------------------------------------------------------------------------------------------
static void populateLayoutThemeComboBox(const AsciiString& savedTheme)
{
	if (!comboBoxLayoutTheme)
		return;

	static const char* layoutThemeLabels[REBORN_LAYOUT_THEME_COUNT] =
	{
		"GUI:LayoutThemeDefault",
		"GUI:LayoutThemeZeroHour",
		"GUI:LayoutThemeGenerals",
		"GUI:LayoutThemeRandom"
	};

	GadgetComboBoxReset(comboBoxLayoutTheme);

	const Color white = GameMakeColor(255, 255, 255, 255);
	for (Int i = 0; i < REBORN_LAYOUT_THEME_COUNT; ++i)
	{
		GadgetComboBoxAddEntry(comboBoxLayoutTheme, TheGameText->fetch(layoutThemeLabels[i]), white);
		GadgetComboBoxSetItemData(comboBoxLayoutTheme, i, (void*)(UnsignedInt)i);
	}

	Int selectedTheme = REBORN_LAYOUT_THEME_DEFAULT;
	if (savedTheme.compareNoCase("ZeroHour") == 0)
		selectedTheme = REBORN_LAYOUT_THEME_ZERO_HOUR;
	else if (savedTheme.compareNoCase("Generals") == 0)
		selectedTheme = REBORN_LAYOUT_THEME_GENERALS;
	else if (savedTheme.compareNoCase("Random") == 0)
		selectedTheme = REBORN_LAYOUT_THEME_RANDOM;

	GadgetComboBoxSetSelectedPos(comboBoxLayoutTheme, selectedTheme, TRUE);
	GadgetComboBoxCenterSelectedEntry(comboBoxLayoutTheme);
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Show the accepted HUD options and discard any pending edits on Back. */
//-------------------------------------------------------------------------------------------------
static void syncHudCounterCheckboxes()
{
	if (checkShowHudClocks)
		GadgetCheckBoxSetChecked(checkShowHudClocks, GetShowHudClocks());
	if (checkShowHudPerformance)
		GadgetCheckBoxSetChecked(checkShowHudPerformance, GetShowHudPerformance());
}

static void saveAdvancedSettings()
{
	UserPreferences rebornPreferences;
	LoadRebornOmegaPreferences(rebornPreferences);

	if (checkZoomFactor)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkZoomFactor);
		rebornPreferences["UseMiddleMouseCameraZoomOut"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_middleMouseCameraZoomOut = enabled;
	}

	if (checkShowCommunicatorButton)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkShowCommunicatorButton);
		rebornPreferences["ShowCommunicatorButton"] = enabled ? "yes" : "no";

		if (TheControlBar)
			TheControlBar->setGlobalCommunicatorButtonEnabled(enabled);
	}

	// Reborn: Apply accepted shortcut visibility immediately, including during a running game.
	if (checkShowShortcutsOnButtons)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkShowShortcutsOnButtons);
		rebornPreferences["ShowShortcutsOnButtons"] = enabled ? "yes" : "no";
		if (TheControlBar)
			TheControlBar->setShowShortcutsOnButtons(enabled);
	}

	const Bool canChangeGameFps = !TheGameLogic->isInInteractiveGame();

	// Reborn: Refresh existing models and colored texture copies immediately when this preference is accepted.
	if (checkLegacyInfantryTextures)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkLegacyInfantryTextures);
		const Bool applied = ApplyLegacyInfantryTextures(enabled);
		const Bool current = GetLegacyInfantryTextures();
		rebornPreferences["UseLegacyInfantryTextures"] = current ? "yes" : "no";
		GadgetCheckBoxSetChecked(checkLegacyInfantryTextures, current);
		if (!applied)
			MessageBoxOk(TheGameText->fetch("GUI:UseLegacyInfantryTextures"),
				TheGameText->fetch("GUI:LegacyInfantryTexturesFailed"), nullptr);
	}

	if (canChangeGameFps && checkCampaignGameplay60Fps)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkCampaignGameplay60Fps);
		rebornPreferences["CampaignGameplay60FPS"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_campaignGameplay60Fps = enabled;
	}

	if (canChangeGameFps && checkCampaignCinematic60Fps)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkCampaignCinematic60Fps);
		rebornPreferences["CampaignCinematic60FPS"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_campaignCinematic60Fps = enabled;
	}

	if (canChangeGameFps && checkSkirmish60Fps)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkSkirmish60Fps);
		rebornPreferences["Skirmish60FPS"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_skirmish60Fps = enabled;
	}

	if (canChangeGameFps && checkChallenge60Fps)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkChallenge60Fps);
		rebornPreferences["Challenge60FPS"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_challenge60Fps = enabled;
	}

	if (canChangeGameFps && checkShellMap60Fps)
	{
		const Bool enabled = GadgetCheckBoxIsChecked(checkShellMap60Fps);
		rebornPreferences["ShellMap60FPS"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_shellMap60Fps = enabled;
	}

	if (comboBoxLayoutTheme)
	{
		Int selectedTheme = REBORN_LAYOUT_THEME_DEFAULT;
		GadgetComboBoxGetSelectedPos(comboBoxLayoutTheme, &selectedTheme);

		static const char* layoutThemeValues[REBORN_LAYOUT_THEME_COUNT] =
		{
			"Default",
			"ZeroHour",
			"Generals",
			"Random"
		};

		if (selectedTheme < 0 || selectedTheme >= REBORN_LAYOUT_THEME_COUNT)
			selectedTheme = REBORN_LAYOUT_THEME_DEFAULT;

		// Reborn: Persist and apply the visual theme without changing campaign-specific game behavior.
		rebornPreferences["LayoutTheme"] = layoutThemeValues[selectedTheme];
		TheWritableGlobalData->m_layoutTheme = (RebornLayoutTheme)selectedTheme;
	}

	// Reborn: Persist only the toggle; choose shipped art automatically from display resolution.
	s_pendingCustomControlBarEnabled = checkUseCustomControlBar && GadgetCheckBoxIsChecked(checkUseCustomControlBar);
	rebornPreferences["UseCustomControlBar"] = s_pendingCustomControlBarEnabled ? "yes" : "no";
	rebornPreferences.erase("CustomControlBarResolution");
	// Reborn: Compare with applied state to avoid repeated rebuild loops.
	s_customControlBarRefreshPending = s_pendingCustomControlBarEnabled != UseCustomControlBar();
	// Reborn: Save visibility without overwriting existing font sizes, FPS limits or observer settings.
	const Bool showHudClocks = checkShowHudClocks ? GadgetCheckBoxIsChecked(checkShowHudClocks) : GetShowHudClocks();
	const Bool showHudPerformance = checkShowHudPerformance ? GadgetCheckBoxIsChecked(checkShowHudPerformance) : GetShowHudPerformance();
	if (checkShowHudClocks)
		rebornPreferences.setBool("ShowHudClocks", showHudClocks);
	if (checkShowHudPerformance)
		rebornPreferences.setBool("ShowHudPerformance", showHudPerformance);
	WriteRebornOmegaPreferences(rebornPreferences);
	SetHudCounterVisibility(showHudClocks, showHudPerformance);

	if (canChangeGameFps && TheGameLogic->getGameMode() == GAME_SHELL)
	{
		if (TheGlobalData->m_shellMap60Fps)
		{
			TheFramePacer->setFramesPerSecondLimit(60);
			TheFramePacer->setLogicTimeScaleFps(LOGICFRAMES_PER_SECOND);
			TheFramePacer->enableLogicTimeScale(TRUE);
			TheWritableGlobalData->m_useFpsLimit = TRUE;
		}
		else
		{
			TheFramePacer->setFramesPerSecondLimit(TheGlobalData->m_framesPerSecondLimit);
			TheFramePacer->enableLogicTimeScale(FALSE);
		}
	}

	if (checkAutomaticUpdateChecks)
	{
		SetRebornOmegaAutomaticUpdateChecksEnabled(
			GadgetCheckBoxIsChecked(checkAutomaticUpdateChecks));
	}
}

static void saveOptions()
{
	Int index;
	Int val;
	//-------------------------------------------------------------------------------------------------
//	// provider type
//	Bool isChecked = GadgetCheckBoxIsChecked(checkAudioHardware);
//	TheAudio->setHardwareAccelerated(isChecked);
//	(*pref)["3DAudioProvider"] = TheAudio->getProviderName(TheAudio->getSelectedProvider());
//
	//-------------------------------------------------------------------------------------------------
//	// speaker type
	//	isChecked = GadgetCheckBoxIsChecked(checkAudioSurround);
	//	TheAudio->setSpeakerSurround(isChecked);
	//	(*pref)["SpeakerType"] = TheAudio->translateUnsignedIntToSpeakerType(TheAudio->getSpeakerType());
	//
	//-------------------------------------------------------------------------------------------------
	// language filter
	if( GadgetCheckBoxIsChecked( checkLanguageFilter ) )
	{
			//GadgetCheckBoxSetChecked( checkLanguageFilter, true);
			TheWritableGlobalData->m_languageFilterPref = true;
			(*pref)["LanguageFilter"] = "true";
	}
	else
	{
			//GadgetCheckBoxSetChecked( checkLanguageFilter, false);
			TheWritableGlobalData->m_languageFilterPref = false;
			(*pref)["LanguageFilter"] = "false";
	}


	//-------------------------------------------------------------------------------------------------
	// Custom game detail settings.
	GadgetComboBoxGetSelectedPos( comboBoxDetail, &index );
	if (index == STATIC_GAME_LOD_CUSTOM)
	{
 		//-------------------------------------------------------------------------------------------------
 		// Texture resolution slider
		{
		 		val = 2 - GadgetSliderGetPosition(sliderTextureResolution);

				AsciiString prefString;
				prefString.format("%d",val);
				(*pref)["TextureReduction"] = prefString;

				TheWritableGlobalData->m_textureReductionFactor = val;
				TheGameClient->setTextureLOD(val);
		}

		TheWritableGlobalData->m_useShadowVolumes = GadgetCheckBoxIsChecked( check3DShadows );
		(*pref)["UseShadowVolumes"] = TheWritableGlobalData->m_useShadowVolumes ? "yes" : "no";

		TheWritableGlobalData->m_useShadowDecals = GadgetCheckBoxIsChecked( check2DShadows );
		(*pref)["UseShadowDecals"] = TheWritableGlobalData->m_useShadowDecals ? "yes" : "no";

		TheWritableGlobalData->m_useCloudMap = GadgetCheckBoxIsChecked( checkCloudShadows );
		(*pref)["UseCloudMap"] = TheGlobalData->m_useCloudMap ? "yes" : "no";

		TheWritableGlobalData->m_useLightMap = GadgetCheckBoxIsChecked( checkGroundLighting );
		(*pref)["UseLightMap"] = TheGlobalData->m_useLightMap ? "yes" : "no";

		TheWritableGlobalData->m_showSoftWaterEdge = GadgetCheckBoxIsChecked( checkSmoothWater );
		(*pref)["ShowSoftWaterEdge"] = TheGlobalData->m_showSoftWaterEdge ? "yes" : "no";

		TheWritableGlobalData->m_useDrawModuleLOD = !GadgetCheckBoxIsChecked( checkExtraAnimations );
		TheWritableGlobalData->m_useTreeSway = !TheWritableGlobalData->m_useDrawModuleLOD;	//borrow same setting.
		(*pref)["ExtraAnimations"] = TheGlobalData->m_useDrawModuleLOD ? "no" : "yes";

		TheWritableGlobalData->m_enableDynamicLOD = !GadgetCheckBoxIsChecked( checkNoDynamicLod );
		(*pref)["DynamicLOD"] = TheGlobalData->m_enableDynamicLOD ? "yes" : "no";

		TheWritableGlobalData->m_useHeatEffects = GadgetCheckBoxIsChecked( checkHeatEffects );
		(*pref)["HeatEffects"] = TheGlobalData->m_useHeatEffects ? "yes" : "no";

		// Never write this out
		//TheWritableGlobalData->m_useFpsLimit = !GadgetCheckBoxIsChecked( checkUnlockFps );
		//(*pref)["FPSLimit"] = TheGlobalData->m_useFpsLimit ? "yes" : "no";

		TheWritableGlobalData->m_enableBehindBuildingMarkers = GadgetCheckBoxIsChecked( checkBuildingOcclusion );
		(*pref)["BuildingOcclusion"] = TheWritableGlobalData->m_enableBehindBuildingMarkers ? "yes" : "no";

		TheWritableGlobalData->m_useTrees = GadgetCheckBoxIsChecked( checkProps);
		(*pref)["ShowTrees"] = TheWritableGlobalData->m_useTrees ? "yes" : "no";

 		//-------------------------------------------------------------------------------------------------
		// Particle Cap slider
		{
				AsciiString prefString;

		 		val = GadgetSliderGetPosition(sliderParticleCap);

				prefString.format("%d",val);
				(*pref)["MaxParticleCount"] = prefString;

				TheWritableGlobalData->m_maxParticleCount = val;
		}
	}

	//-------------------------------------------------------------------------------------------------
	// LOD
	if (comboBoxDetail && comboBoxDetail->winGetEnabled())
	{
		GadgetComboBoxGetSelectedPos( comboBoxDetail, &index );
		const Bool levelChanged = TheGameLODManager->setStaticLODLevel((StaticGameLODLevel)index);

		if (levelChanged)
			(*pref)["StaticGameLOD"] = TheGameLODManager->getStaticGameLODLevelName(TheGameLODManager->getStaticLODLevel());
	}

	//-------------------------------------------------------------------------------------------------
	// IP address
	if (comboBoxLANIP && comboBoxLANIP->winGetEnabled())
	{
		UnsignedInt ip;
		GadgetComboBoxGetSelectedPos(comboBoxLANIP, &index);
		if (index>=0 && TheGlobalData)
		{
			ip = (UnsignedInt)(uintptr_t)GadgetComboBoxGetItemData(comboBoxLANIP, index);
			TheWritableGlobalData->m_defaultIP = ip;
			pref->setLANIPAddress(ip);
		}
	}

	if (comboBoxOnlineIP && comboBoxOnlineIP->winGetEnabled())
	{
		UnsignedInt ip;
		GadgetComboBoxGetSelectedPos(comboBoxOnlineIP, &index);
		if (index>=0)
		{
			ip = (UnsignedInt)(uintptr_t)GadgetComboBoxGetItemData(comboBoxOnlineIP, index);
			pref->setOnlineIPAddress(ip);
		}
	}

	//-------------------------------------------------------------------------------------------------
	// Firewall Port Override
	GameWindow *textEntryFirewallPortOverride = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenu.wnd:TextEntryFirewallPortOverride"));
	if (textEntryFirewallPortOverride && textEntryFirewallPortOverride->winGetEnabled())
	{
		UnicodeString uStr = GadgetTextEntryGetText(textEntryFirewallPortOverride);
		AsciiString aStr;
		aStr.translate(uStr);
		Int portOverride = atoi(aStr.str());
		if (portOverride < 0 || portOverride > 65535)
			portOverride = 0;
		if (TheGlobalData->m_firewallPortOverride != portOverride)
		{	TheWritableGlobalData->m_firewallPortOverride = portOverride;
		    aStr.format("%d", portOverride);
			(*pref)["FirewallPortOverride"] = aStr;
		}
	}

	//-------------------------------------------------------------------------------------------------
	// Reborn: Ignore locked personal camera controls while the host limit is in effect.
	if (checkMaxCameraHeight && textEntryMaxCameraHeight && CanUseRebornPersonalCameraHeight())
	{
		Bool enabled = GadgetCheckBoxIsChecked(checkMaxCameraHeight);

		UserPreferences rebornPreferences;

		LoadRebornOmegaPreferences(rebornPreferences);

		rebornPreferences["UseCustomMaxCameraHeight"] =
			enabled ? "yes" : "no";

		if (enabled)
		{
			UnicodeString uStr =
				GadgetTextEntryGetText(textEntryMaxCameraHeight);

			AsciiString aStr;
			aStr.translate(uStr);

			Real oldValue =
				TheGlobalData->m_maxCameraHeight;

			Real value =
				(Real)atof(aStr.str());

			value =
				std::clamp(value, 310.0f, 750.0f);

			TheWritableGlobalData->m_maxCameraHeight =
				value;

			if (oldValue != value && TheTacticalView)
			{
				TheTacticalView->setMaxHeightAboveGround(value);

				if (TheGameLogic && TheGameLogic->getGameMode() == GAME_SHELL)
				{
					TheTacticalView->previewShellMapCameraHeight(value);
				}
				else
				{
					TheTacticalView->setHeightAboveGround(value);
					TheTacticalView->setZoom(1.0f);
				}
			}

			AsciiString prefString;
			prefString.format("%.0f", value);

			rebornPreferences["MaxCameraHeight"] =
				prefString;

			UnicodeString correctedUStr;
			correctedUStr.translate(prefString);

			GadgetTextEntrySetText(
				textEntryMaxCameraHeight,
				correctedUStr);
		}
		else
		{
			Real oldValue =
				TheGlobalData->m_maxCameraHeight;

			Real value =
				TheGlobalData->m_defaultMaxCameraHeight;

			TheWritableGlobalData->m_maxCameraHeight =
				value;

			if (oldValue != value && TheTacticalView)
			{
				TheTacticalView->setMaxHeightAboveGround(value);

				if (TheGameLogic && TheGameLogic->getGameMode() == GAME_SHELL)
				{
					TheTacticalView->previewShellMapCameraHeight(value);
				}
				else
				{
					TheTacticalView->setHeightAboveGround(value);
					TheTacticalView->setZoom(1.0f);
				}
			}

			UnicodeString uStr;
			AsciiString aStr;

			aStr.format(
				"%.0f",
				TheGlobalData->m_defaultMaxCameraHeight);

			uStr.translate(aStr);

			GadgetTextEntrySetText(
				textEntryMaxCameraHeight,
				uStr);
		}

		WriteRebornOmegaPreferences(rebornPreferences);
	}

	saveAdvancedSettings();

	//-------------------------------------------------------------------------------------------------
	// antialiasing
  GadgetComboBoxGetSelectedPos(comboBoxAntiAliasing, &index);
  if( index >= 0 )
  {
		Int mode = WW3D::MULTISAMPLE_MODE_NONE;

		// TheSuperHackers @info We are converting comboBox entry position to MultiSampleModeEnum values
		index = std::clamp(index, (int)OptionPreferences::AntiAliasingMode_OFF, (int)OptionPreferences::AntiAliasingMode_MSAA_8X);
		mode = (index > 0) ? 1 << index : 0;

		TheWritableGlobalData->m_antiAliasLevel = mode;
    AsciiString prefString;
		prefString.format("%d", mode);
		(*pref)["AntiAliasing"] = prefString;
  }

	//-------------------------------------------------------------------------------------------------
	// texture filter mode
	val = pref->getTextureFilterMode();
	if (val >= 0)
	{
		val = std::clamp(val, (int)TextureFilterClass::TEXTURE_FILTER_NONE, (int)TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC);

		TheWritableGlobalData->m_textureFilteringMode = val;
		AsciiString prefString;
		prefString = TextureFilterClass::TextureFilterModeString[val];
		(*pref)["TextureFilter"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// anisotropy level
	val = pref->getTextureAnisotropyLevel();
	if (val >= 0)
	{
		val = std::clamp(val, (int)TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC_2X, (int)TextureFilterClass::TEXTURE_FILTER_ANISOTROPIC_16X);

		TheWritableGlobalData->m_textureAnisotropyLevel = val;
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["AnisotropyLevel"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// mouse mode
	TheWritableGlobalData->m_useAlternateMouse = GadgetCheckBoxIsChecked(checkAlternateMouse);
	(*pref)["UseAlternateMouse"] = TheWritableGlobalData->m_useAlternateMouse ? "yes" : "no";

	// TheSuperHackers @todo Add check box ?
	{
		Bool useRightMouseScrollWithAlternateMouse = pref->getRightMouseScrollWithAlternateMouseEnabled();
		(*pref)["UseRightMouseScrollWithAlternateMouse"] = useRightMouseScrollWithAlternateMouse ? "yes" : "no";
		TheWritableGlobalData->m_useRightMouseScrollWithAlternateMouse = useRightMouseScrollWithAlternateMouse;
	}

	TheWritableGlobalData->m_clientRetaliationModeEnabled = GadgetCheckBoxIsChecked(checkRetaliation);
	(*pref)["Retaliation"] = TheWritableGlobalData->m_clientRetaliationModeEnabled? "yes" : "no";

	TheWritableGlobalData->m_doubleClickAttackMove = GadgetCheckBoxIsChecked( checkDoubleClickAttackMove );
	(*pref)["UseDoubleClickAttackMove"] = TheWritableGlobalData->m_doubleClickAttackMove ? "yes" : "no";

	// TheSuperHackers @todo Add combo box ?
	{
		CursorCaptureMode mode = pref->getCursorCaptureMode();
		(*pref)["CursorCaptureEnabledInWindowedGame"] = (mode & CursorCaptureMode_EnabledInWindowedGame) ? "yes" : "no";
		(*pref)["CursorCaptureEnabledInWindowedMenu"] = (mode & CursorCaptureMode_EnabledInWindowedMenu) ? "yes" : "no";
		(*pref)["CursorCaptureEnabledInFullscreenGame"] = (mode & CursorCaptureMode_EnabledInFullscreenGame) ? "yes" : "no";
		(*pref)["CursorCaptureEnabledInFullscreenMenu"] = (mode & CursorCaptureMode_EnabledInFullscreenMenu) ? "yes" : "no";
		TheMouse->setCursorCaptureMode(mode);
	}

	// TheSuperHackers @todo Add combo box ?
	{
		ScreenEdgeScrollMode mode = pref->getScreenEdgeScrollMode();
		(*pref)["ScreenEdgeScrollEnabledInWindowedApp"] = (mode & ScreenEdgeScrollMode_EnabledInWindowedApp) ? "yes" : "no";
		(*pref)["ScreenEdgeScrollEnabledInFullscreenApp"] = (mode & ScreenEdgeScrollMode_EnabledInFullscreenApp) ? "yes" : "no";
		TheLookAtTranslator->setScreenEdgeScrollMode(mode);
	}

	// TheSuperHackers @todo Add checkbox ?
	{
		Bool enabled = pref->getPlayerObserverEnabled();
		(*pref)["PlayerObserverEnabled"] = enabled ? "yes" : "no";
		TheWritableGlobalData->m_enablePlayerObserver = enabled;
	}

	// TheSuperHackers @todo Add checkbox ?
	{
		Bool enabled = pref->getArchiveReplaysEnabled();
		(*pref)["ArchiveReplays"] = enabled ? "yes" : "no";
		TheRecorder->setArchiveEnabled(enabled);
	}

	//-------------------------------------------------------------------------------------------------
	// scroll speed val
	val = GadgetSliderGetPosition(sliderScrollSpeed);
	if(val > 0)
	{
		TheWritableGlobalData->m_keyboardScrollFactor = val/100.0f;
		DEBUG_LOG(("Scroll Speed val %d, keyboard scroll factor %f", val, TheGlobalData->m_keyboardScrollFactor));
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["ScrollFactor"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// draw scroll anchor
	{
		if( TheInGameUI->getDrawRMBScrollAnchor() )
				(*pref)["DrawScrollAnchor"] = "yes";
		else
				(*pref)["DrawScrollAnchor"] = "no";
	}

	//-------------------------------------------------------------------------------------------------
	// move scroll anchor
	{
		if( TheInGameUI->getMoveRMBScrollAnchor() )
				(*pref)["MoveScrollAnchor"] = "yes";
		else
				(*pref)["MoveScrollAnchor"] = "no";
	}

	//-------------------------------------------------------------------------------------------------
	// slider music volume
	val = GadgetSliderGetPosition(sliderMusicVolume);
	if(val != -1)
	{
    AsciiString prefString;
    prefString.format("%d", val);
    (*pref)["MusicVolume"] = prefString;
    TheAudio->setVolume(val / 100.0f, (AudioAffect) (AudioAffect_Music | AudioAffect_SystemSetting));
	}

	//-------------------------------------------------------------------------------------------------
	// slider SFX volume
	val = GadgetSliderGetPosition(sliderSFXVolume);
	if(val != -1)
	{
		//Both 2D and 3D sound effects are sharing the same slider. However, there is a
		//relative slider that gets applied to one of these values to lower that sound volume.
		Real sound2DVolume = val / 100.0f;
		Real sound3DVolume = val / 100.0f;
		Real relative2DVolume = TheAudio->getAudioSettings()->m_relative2DVolume;
		relative2DVolume = std::min(std::max(relative2DVolume, -1.0f), 1.0f);
		if( relative2DVolume < 0.0f )
		{
			//Lower the 2D volume
			sound2DVolume *= 1.0f + relative2DVolume;
		}
		else
		{
			//Lower the 3D volume
			sound3DVolume *= 1.0f - relative2DVolume;
		}

		//Apply the sound volumes in the audio system now.
    TheAudio->setVolume( sound2DVolume, (AudioAffect) (AudioAffect_Sound | AudioAffect_SystemSetting) );
		TheAudio->setVolume( sound3DVolume, (AudioAffect) (AudioAffect_Sound3D | AudioAffect_SystemSetting) );

		//Save the settings in the options.ini.
    AsciiString prefString;
    prefString.format("%d", REAL_TO_INT( sound2DVolume * 100.0f ) );
    (*pref)["SFXVolume"] = prefString;
    prefString.format("%d", REAL_TO_INT( sound3DVolume * 100.0f ) );
		(*pref)["SFX3DVolume"] = prefString;
	}

	//-------------------------------------------------------------------------------------------------
	// slider Voice volume
	val = GadgetSliderGetPosition(sliderVoiceVolume);
	if(val != -1)
	{
    AsciiString prefString;
    prefString.format("%d", val);
    (*pref)["VoiceVolume"] = prefString;
    TheAudio->setVolume(val / 100.0f, (AudioAffect) (AudioAffect_Speech | AudioAffect_SystemSetting));
	}

	//-------------------------------------------------------------------------------------------------
	// Money tick volume
	// TheSuperHackers @todo Add options slider ?
	{
		val = pref->getMoneyTransactionVolume();
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["MoneyTransactionVolume"] = prefString;
		TheAudio->friend_getAudioSettings()->m_preferredMoneyTransactionVolume = val / 100.0f;
	}

	//-------------------------------------------------------------------------------------------------
	// Play audio in background
	{
		Bool enabled = pref->getPlayAudioInBackground();
		AsciiString prefString;
		prefString = enabled ? "yes" : "no";
		(*pref)["PlayAudioInBackground"] = prefString;
		TheAudio->friend_getAudioSettings()->m_playAudioInBackground = enabled;
	}

 	//-------------------------------------------------------------------------------------------------
 	// slider Gamma
 	val = GadgetSliderGetPosition(sliderGamma);
 	if(val != -1)
 	{
		Real gammaval=1.0f;
		//generate a value between 0.6 and 2.0.
		if (val < 50)
		{
			//darker gamma
			if (val <= 0)
				gammaval = 0.6f;
			else
				gammaval=1.0f-(0.4f) * (Real)(50-val)/50.0f;
		}
		else
		if (val > 50)
			gammaval=1.0f+(1.0f) * (Real)(val-50)/50.0f;

 		AsciiString prefString;
 		prefString.format("%d", val);
 		(*pref)["Gamma"] = prefString;

		if (TheGlobalData->m_displayGamma != gammaval)
		{	TheWritableGlobalData->m_displayGamma = gammaval;
			TheDisplay->setGamma(TheGlobalData->m_displayGamma,0.0f, 1.0f, FALSE);
		}
 	}

	//-------------------------------------------------------------------------------------------------
	// Set Network Latency Font Size
	val = pref->getNetworkLatencyFontSize();
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["NetworkLatencyFontSize"] = prefString;
		TheInGameUI->refreshNetworkLatencyResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set Render FPS Font Size
	val = pref->getRenderFpsFontSize();
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["RenderFpsFontSize"] = prefString;
		TheInGameUI->refreshRenderFpsResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set System Time Font Size
	val = pref->getSystemTimeFontSize(); // TheSuperHackers @todo replace with options input when applicable
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["SystemTimeFontSize"] = prefString;
		TheInGameUI->refreshSystemTimeResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set Game Time Font Size
	val = pref->getGameTimeFontSize(); // TheSuperHackers @todo replace with options input when applicable
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["GameTimeFontSize"] = prefString;
		TheInGameUI->refreshGameTimeResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set Player Info List Font Size
	val = pref->getPlayerInfoListFontSize();
	if (val >= 0)
	{
		AsciiString prefString;
		prefString.format("%d", val);
		(*pref)["PlayerInfoListFontSize"] = prefString;
		TheInGameUI->refreshPlayerInfoListResources();
	}

	//-------------------------------------------------------------------------------------------------
	// Set User Font Scaling Percentage
	val = pref->getResolutionFontAdjustment() * 100.0f; // TheSuperHackers @todo replace with options input when applicable
	if (val >= 0 || val == -100)
	{
		AsciiString prefString;
		prefString.format("%d", REAL_TO_INT( val ) );
		(*pref)["ResolutionFontAdjustment"] = prefString;
		TheGlobalLanguageData->m_userResolutionFontSizeAdjustment = (Real)val / 100.0f;
	}

	//-------------------------------------------------------------------------------------------------
	// Set Money Per Minute
	{
		Bool show = pref->getShowMoneyPerMinute();
		AsciiString prefString;
		prefString = show ? "yes" : "no";
		(*pref)["ShowMoneyPerMinute"] = prefString;
		TheWritableGlobalData->m_showMoneyPerMinute = show;
	}

	//-------------------------------------------------------------------------------------------------
	// Set Game Window Transition Speed Multiplier
	{
		Real speed = pref->getGameWindowTransitionSpeedMultiplier();
		AsciiString prefString;
		prefString.format("%g", speed);
		(*pref)["GameWindowTransitionSpeedMultiplier"] = prefString;
		TheWritableGlobalData->m_gameWindowTransitionSpeedMultiplier = speed;
	}

	//-------------------------------------------------------------------------------------------------
	// Set JPEG screenshot quality
	{
		Int quality = pref->getJpegQuality();
		AsciiString prefString;
		prefString.format("%d", quality);
		(*pref)["JpegQuality"] = prefString;
		TheWritableGlobalData->m_jpegQuality = quality;
	}

	//-------------------------------------------------------------------------------------------------
	// Resolution
	//
	// TheSuperHackers @bugfix xezon 12/06/2025 Now performs the resolution change at the very end of
	// processing all the options. This is necessary, because recreating the Shell will destroy the
	// Options Menu and therefore prevent any further ui gadget interactions afterwards.

	GadgetComboBoxGetSelectedPos( comboBoxResolution, &index );
	Int xres, yres, bitDepth;

	oldDispSettings.xRes = TheDisplay->getWidth();
	oldDispSettings.yRes = TheDisplay->getHeight();
	oldDispSettings.bitDepth = TheDisplay->getBitDepth();
	oldDispSettings.windowed = TheDisplay->getWindowed();

	if (comboBoxResolution && comboBoxResolution->winGetEnabled() && index < TheDisplay->getDisplayModeCount() && index >= 0)
	{
		TheDisplay->getDisplayModeDescription(index,&xres,&yres,&bitDepth);
		if (TheGlobalData->m_xResolution != xres || TheGlobalData->m_yResolution != yres)
		{
			if (TheDisplay->setDisplayMode(xres,yres,bitDepth,TheDisplay->getWindowed()))
			{
				dispChanged = TRUE;
				TheWritableGlobalData->m_xResolution = xres;
				TheWritableGlobalData->m_yResolution = yres;

				TheHeaderTemplateManager->onResolutionChanged();
				TheMouse->onResolutionChanged();

				//Save new settings for a dialog box confirmation after options are accepted
				newDispSettings.xRes = xres;
				newDispSettings.yRes = yres;
				newDispSettings.bitDepth = bitDepth;
				newDispSettings.windowed = TheDisplay->getWindowed();

				AsciiString prefString;
				prefString.format("%d %d", xres, yres );
				(*pref)["Resolution"] = prefString;

				TheShell->recreateWindowLayouts();

				TheInGameUI->recreateControlBar();
				TheInGameUI->refreshCustomUiResources();

				return;
			}
		}
	}

	// MUST NEVER ADD ANOTHER OPTION HERE AT THE END !
}

static void DestroyOptionsLayout() {

	// Reborn: Destroying windows for a theme refresh does not mean the user closed Options.
	if (!s_optionsVisualRefreshInProgress)
		SignalUIInteraction(SHELL_SCRIPT_HOOK_OPTIONS_CLOSED);

	TheShell->destroyOptionsLayout();
	OptionsLayout = nullptr;
}

static void showAdvancedOptions()
{
	GameWindow* advancedSettingsButton = TheWindowManager->winGetWindowFromId(
		nullptr, GetOptionsMenuChildKey("ButtonAdvancedSettings"));
	if (advancedSettingsButton)
		advancedSettingsButton->winHide(TRUE); // Reborn: Keep the Advanced button behind either theme's custom LOD panel.

	WinAdvancedDisplay->winHide(FALSE);
}

static void acceptAdvancedOptions()
{
	WinAdvancedDisplay->winHide(TRUE);

	GameWindow* advancedSettingsButton = TheWindowManager->winGetWindowFromId(
		nullptr, GetOptionsMenuChildKey("ButtonAdvancedSettings"));
	if (advancedSettingsButton)
		advancedSettingsButton->winHide(FALSE); // Reborn: Restore the Advanced button after accepting custom LOD settings.
}

static void cancelAdvancedOptions()
{
	//restore the detail selection back to initial state
	GadgetComboBoxSetSelectedPos(comboBoxDetail, (Int)TheGameLODManager->getStaticLODLevel());

	WinAdvancedDisplay->winHide(TRUE);

	GameWindow* advancedSettingsButton = TheWindowManager->winGetWindowFromId(
		nullptr, GetOptionsMenuChildKey("ButtonAdvancedSettings"));
	if (advancedSettingsButton)
		advancedSettingsButton->winHide(FALSE); // Reborn: Restore the Advanced button after cancelling custom LOD settings.
}

static void showAdvancedSettings()
{
	if (!WinAdvancedSettings)
		return;

	// Reborn: Draw expanded lists above the lower panels and controls in either layout.
	if (comboBoxLayoutTheme && comboBoxLayoutTheme->winGetParent())
		comboBoxLayoutTheme->winGetParent()->winBringToTop();
	if (comboBoxLayoutTheme)
		comboBoxLayoutTheme->winBringToTop();

	GameWindow* advancedSettingsButton = TheWindowManager->winGetWindowFromId(
		nullptr, GetOptionsMenuChildKey("ButtonAdvancedSettings"));
	if (advancedSettingsButton)
		advancedSettingsButton->winHide(TRUE);

	advancedSettingsOriginalZoomFactor = checkZoomFactor && GadgetCheckBoxIsChecked(checkZoomFactor);
	// Reborn: Back restores the selection without reloading textures.
	advancedSettingsOriginalLegacyInfantryTextures = checkLegacyInfantryTextures && GadgetCheckBoxIsChecked(checkLegacyInfantryTextures);
	// Reborn: Preserve the custom control bar toggle so Back can discard edits.
	advancedSettingsOriginalUseCustomControlBar = checkUseCustomControlBar &&
		GadgetCheckBoxIsChecked(checkUseCustomControlBar);
	advancedSettingsOriginalAutomaticUpdates =
		checkAutomaticUpdateChecks && GadgetCheckBoxIsChecked(checkAutomaticUpdateChecks);
	advancedSettingsOriginalShowCommunicatorButton =
		checkShowCommunicatorButton && GadgetCheckBoxIsChecked(checkShowCommunicatorButton);
	// Reborn: Snapshot the shortcut setting when opening Advanced Settings.
	advancedSettingsOriginalShowShortcutsOnButtons =
		checkShowShortcutsOnButtons && GadgetCheckBoxIsChecked(checkShowShortcutsOnButtons);
	advancedSettingsOriginalGameplay60Fps =
		checkCampaignGameplay60Fps && GadgetCheckBoxIsChecked(checkCampaignGameplay60Fps);
	advancedSettingsOriginalCinematic60Fps =
		checkCampaignCinematic60Fps && GadgetCheckBoxIsChecked(checkCampaignCinematic60Fps);
	advancedSettingsOriginalSkirmish60Fps =
		checkSkirmish60Fps && GadgetCheckBoxIsChecked(checkSkirmish60Fps);
	advancedSettingsOriginalChallenge60Fps =
		checkChallenge60Fps && GadgetCheckBoxIsChecked(checkChallenge60Fps);
	advancedSettingsOriginalShellMap60Fps =
		checkShellMap60Fps && GadgetCheckBoxIsChecked(checkShellMap60Fps);
	if (comboBoxLayoutTheme)
		GadgetComboBoxGetSelectedPos(comboBoxLayoutTheme, &advancedSettingsOriginalLayoutTheme);

	WinAdvancedSettings->winHide(FALSE);
}

static void acceptAdvancedSettings()
{
	const Bool previousGeneralsLayout = s_optionsMenuUsesRebornLayout; // Reborn: Compare against the layout that is currently alive.
	saveAdvancedSettings();

	// Reborn: Apply concrete layout choices immediately; Random intentionally waits for the next normal layout load.
	if (TheGlobalData->m_layoutTheme != REBORN_LAYOUT_THEME_RANDOM)
	{
		s_pendingGeneralsLayout = UseGeneralsLayout();
		s_layoutThemeRefreshPending = s_pendingGeneralsLayout != previousGeneralsLayout;
	}

	if (WinAdvancedSettings)
		WinAdvancedSettings->winHide(TRUE);

	GameWindow* advancedSettingsButton = TheWindowManager->winGetWindowFromId(
		nullptr, GetOptionsMenuChildKey("ButtonAdvancedSettings"));
	if (advancedSettingsButton)
		advancedSettingsButton->winHide(FALSE);
}

static void setAdvancedSettingsDefaults()
{
	// Reborn: Defaults restores both HUD groups when accepted.
	if (checkShowHudClocks)
		GadgetCheckBoxSetChecked(checkShowHudClocks, TRUE);
	if (checkShowHudPerformance)
		GadgetCheckBoxSetChecked(checkShowHudPerformance, TRUE);
	// Reborn: The current mod textures remain the default.
	if (checkLegacyInfantryTextures)
		GadgetCheckBoxSetChecked(checkLegacyInfantryTextures, FALSE);
	if (checkAutomaticUpdateChecks)
		GadgetCheckBoxSetChecked(checkAutomaticUpdateChecks, TRUE);
	if (checkZoomFactor)
		GadgetCheckBoxSetChecked(checkZoomFactor, FALSE);
	if (checkShowCommunicatorButton)
		GadgetCheckBoxSetChecked(checkShowCommunicatorButton, TRUE);
	// Reborn: Shortcut labels are disabled by default.
	if (checkShowShortcutsOnButtons)
		GadgetCheckBoxSetChecked(checkShowShortcutsOnButtons, FALSE);

	if (!TheGameLogic->isInInteractiveGame())
	{
		if (checkCampaignGameplay60Fps)
			GadgetCheckBoxSetChecked(checkCampaignGameplay60Fps, FALSE);
		if (checkCampaignCinematic60Fps)
			GadgetCheckBoxSetChecked(checkCampaignCinematic60Fps, FALSE);
		if (checkSkirmish60Fps)
			GadgetCheckBoxSetChecked(checkSkirmish60Fps, FALSE);
		if (checkChallenge60Fps)
			GadgetCheckBoxSetChecked(checkChallenge60Fps, FALSE);
		if (checkShellMap60Fps)
			GadgetCheckBoxSetChecked(checkShellMap60Fps, FALSE);
	}

	// Reborn: Custom control bars are opt-in; Defaults clears the toggle.
	if (checkUseCustomControlBar)
		GadgetCheckBoxSetChecked(checkUseCustomControlBar, FALSE);
	if (comboBoxLayoutTheme)
	{
		GadgetComboBoxSetSelectedPos(comboBoxLayoutTheme, REBORN_LAYOUT_THEME_DEFAULT, TRUE);
		GadgetComboBoxCenterSelectedEntry(comboBoxLayoutTheme);
	}
}

static void cancelAdvancedSettings()
{
	syncHudCounterCheckboxes(); // Reborn: Back leaves the currently visible HUD unchanged.
	// Reborn: Discard the pending texture selection without touching the renderer.
	if (checkLegacyInfantryTextures)
		GadgetCheckBoxSetChecked(checkLegacyInfantryTextures, advancedSettingsOriginalLegacyInfantryTextures);
	if (checkZoomFactor)
		GadgetCheckBoxSetChecked(checkZoomFactor, advancedSettingsOriginalZoomFactor);
	if (checkAutomaticUpdateChecks)
		GadgetCheckBoxSetChecked(checkAutomaticUpdateChecks, advancedSettingsOriginalAutomaticUpdates);
	if (checkShowCommunicatorButton)
		GadgetCheckBoxSetChecked(checkShowCommunicatorButton, advancedSettingsOriginalShowCommunicatorButton);
	// Reborn: Restore the saved selection when leaving without accepting.
	if (checkShowShortcutsOnButtons)
		GadgetCheckBoxSetChecked(checkShowShortcutsOnButtons, advancedSettingsOriginalShowShortcutsOnButtons);
	if (checkCampaignGameplay60Fps)
		GadgetCheckBoxSetChecked(checkCampaignGameplay60Fps, advancedSettingsOriginalGameplay60Fps);
	if (checkCampaignCinematic60Fps)
		GadgetCheckBoxSetChecked(checkCampaignCinematic60Fps, advancedSettingsOriginalCinematic60Fps);
	if (checkSkirmish60Fps)
		GadgetCheckBoxSetChecked(checkSkirmish60Fps, advancedSettingsOriginalSkirmish60Fps);
	if (checkChallenge60Fps)
		GadgetCheckBoxSetChecked(checkChallenge60Fps, advancedSettingsOriginalChallenge60Fps);
	if (checkShellMap60Fps)
		GadgetCheckBoxSetChecked(checkShellMap60Fps, advancedSettingsOriginalShellMap60Fps);
	// Reborn: Restore the original toggle without applying appearance changes.
	if (checkUseCustomControlBar)
		GadgetCheckBoxSetChecked(checkUseCustomControlBar, advancedSettingsOriginalUseCustomControlBar);
	if (comboBoxLayoutTheme)
	{
		GadgetComboBoxSetSelectedPos(comboBoxLayoutTheme, advancedSettingsOriginalLayoutTheme, TRUE);
		GadgetComboBoxCenterSelectedEntry(comboBoxLayoutTheme);
	}

	if (WinAdvancedSettings)
		WinAdvancedSettings->winHide(TRUE);

	GameWindow* advancedSettingsButton = TheWindowManager->winGetWindowFromId(
		nullptr, GetOptionsMenuChildKey("ButtonAdvancedSettings"));
	if (advancedSettingsButton)
		advancedSettingsButton->winHide(FALSE);
}

// TheSuperHackers @tweak Now prints additional version information in the version label.
static void initLabelVersion()
{
	//NameKeyType versionID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:LabelVersion" );
	NameKeyType versionID = GetOptionsMenuChildKey("LabelVersion");
	GameWindow *labelVersion = TheWindowManager->winGetWindowFromId( nullptr, versionID );

	if (labelVersion)
	{
		if (TheVersion && TheGlobalData)
		{
			UnicodeString text = TheVersion->getUnicodeProductVersionHashString();
			GadgetStaticTextSetText( labelVersion, text );
		}
		else
		{
			labelVersion->winHide( TRUE );
		}
	}
}

//-------------------------------------------------------------------------------------------------
/** Initialize the options menu */
//-------------------------------------------------------------------------------------------------
void OptionsMenuInit( WindowLayout *layout, void *userData )
{
	SetPopupMessageUsesRebornLayout(s_optionsMenuUsesRebornLayout); // Reborn: Match update and other modal popups to the concrete Options layout theme.

	ignoreSelected = TRUE;
	if (TheGameEngine->getQuitting())
		return;
	OptionsLayout = layout;
	if (!pref)
	{
		pref = NEW OptionPreferences;
	}

	// Reborn: Recreating the visual layout keeps the existing shell audio state and Audio Level counter.
	if (!s_optionsVisualRefreshInProgress)
		SignalUIInteraction(SHELL_SCRIPT_HOOK_OPTIONS_OPENED);

	comboBoxLANIPID = GetOptionsMenuChildKey("ComboBoxIP");
	comboBoxOnlineIPID = GetOptionsMenuChildKey("ComboBoxOnlineIP");
	checkAlternateMouseID = GetOptionsMenuChildKey("CheckAlternateMouse");
	checkRetaliationID = GetOptionsMenuChildKey("Retaliation");
	checkMaxCameraHeightID = GetOptionsMenuChildKey("CheckMaxCameraHeight");
	textEntryMaxCameraHeightID = GetOptionsMenuChildKey("TextEntryMaxCameraHeight");
	checkZoomFactorID = GetOptionsMenuChildKey("CheckZoomFactorAdvanced");
	checkDoubleClickAttackMoveID = GetOptionsMenuChildKey("CheckDoubleClickAttackMove");
	sliderScrollSpeedID = GetOptionsMenuChildKey("SliderScrollSpeed");
	comboBoxAntiAliasingID = GetOptionsMenuChildKey("ComboBoxAntiAliasing");
	comboBoxResolutionID = GetOptionsMenuChildKey("ComboBoxResolution");
	comboBoxDetailID = GetOptionsMenuChildKey("ComboBoxDetail");

	checkLanguageFilterID = GetOptionsMenuChildKey("CheckLanguageFilter");
	//checkSendDelayID = GetOptionsMenuChildKey("CheckSendDelay");
	buttonFirewallRefreshID = GetOptionsMenuChildKey("ButtonFirewallRefresh");

	checkAutomaticUpdateChecksID = GetOptionsMenuChildKey("CheckAutomaticUpdateChecksAdvanced");
	WinAdvancedSettingsID = GetOptionsMenuChildKey("WinAdvancedSettings");
	ButtonAdvancedSettingsDefaultsID = GetOptionsMenuChildKey("ButtonAdvancedSettingsDefaults");
	ButtonAdvancedSettingsAcceptID = GetOptionsMenuChildKey("ButtonAdvancedSettingsAccept");
	ButtonAdvancedSettingsBackID = GetOptionsMenuChildKey("ButtonAdvancedSettingsBack");
	checkCampaignGameplay60FpsID = GetOptionsMenuChildKey("CheckCampaignGameplay60FPS");
	checkCampaignCinematic60FpsID = GetOptionsMenuChildKey("CheckCampaignCinematic60FPS");
	checkSkirmish60FpsID = GetOptionsMenuChildKey("CheckSkirmish60FPS");
	checkChallenge60FpsID = GetOptionsMenuChildKey("CheckChallenge60FPS");
	checkShellMap60FpsID = GetOptionsMenuChildKey("CheckShellMap60FPS");
	comboBoxLayoutThemeID = GetOptionsMenuChildKey("ComboBoxLayoutTheme");
	// Reborn: Resolve the custom control bar controls in either theme.
	checkUseCustomControlBarID = GetOptionsMenuChildKey("CheckUseCustomControlBar");
	checkShowCommunicatorButtonID = GetOptionsMenuChildKey("CheckShowCommunicatorButton");
	// Reborn: Resolve the shortcut toggle for either Options menu theme.
	checkShowShortcutsOnButtonsID = GetOptionsMenuChildKey("CheckShowShortcutsOnButtons");
	checkLegacyInfantryTexturesID = GetOptionsMenuChildKey("CheckLegacyInfantryTextures"); // Reborn: Bind both layout themes through the shared child-key resolver.

	checkDrawAnchorID = GetOptionsMenuChildKey("CheckBoxDrawAnchor");
	checkMoveAnchorID = GetOptionsMenuChildKey("CheckBoxMoveAnchor");

	checkSaveCameraID = GetOptionsMenuChildKey("CheckBoxSaveCamera");
	checkUseCameraID = GetOptionsMenuChildKey("CheckBoxUseCamera");

	sliderMusicVolumeID = GetOptionsMenuChildKey("SliderMusicVolume");
	sliderSFXVolumeID = GetOptionsMenuChildKey("SliderSFXVolume");
	sliderVoiceVolumeID = GetOptionsMenuChildKey("SliderVoiceVolume");
	sliderGammaID = GetOptionsMenuChildKey("SliderGamma");

	WinAdvancedDisplayID = GetOptionsMenuChildKey("WinAdvancedDisplayOptions");
	ButtonAdvancedAcceptID = GetOptionsMenuChildKey("ButtonAdvanceAccept");
	ButtonAdvancedCancelID = GetOptionsMenuChildKey("ButtonAdvanceBack");

	sliderTextureResolutionID = GetOptionsMenuChildKey("LowResSlider");

	check3DShadowsID = GetOptionsMenuChildKey("Check3DShadows");
	check2DShadowsID = GetOptionsMenuChildKey("Check2DShadows");
	checkCloudShadowsID = GetOptionsMenuChildKey("CheckCloudShadows");
	checkGroundLightingID = GetOptionsMenuChildKey("CheckGroundLighting");
	checkSmoothWaterID = GetOptionsMenuChildKey("CheckSmoothWater");
	checkExtraAnimationsID = GetOptionsMenuChildKey("CheckExtraAnimations");
	checkNoDynamicLodID = GetOptionsMenuChildKey("CheckNoDynamicLOD");
	checkHeatEffectsID = GetOptionsMenuChildKey("CheckHeatEffects");
	checkUnlockFpsID = GetOptionsMenuChildKey("CheckUnlockFPS");
	checkBuildingOcclusionID = GetOptionsMenuChildKey("CheckBehindBuilding");
	checkPropsID = GetOptionsMenuChildKey("CheckShowProps");

	sliderParticleCapID = GetOptionsMenuChildKey("ParticleCapSlider");

	//comboBoxLANIPID				 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxIP" );
	comboBoxLANIP					 = TheWindowManager->winGetWindowFromId( nullptr,  comboBoxLANIPID);
	//comboBoxOnlineIPID		 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxOnlineIP" );
	comboBoxOnlineIP			 = TheWindowManager->winGetWindowFromId( nullptr,  comboBoxOnlineIPID);
	//checkAlternateMouseID  = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckAlternateMouse" );
	checkAlternateMouse	   = TheWindowManager->winGetWindowFromId( nullptr, checkAlternateMouseID);
	//checkRetaliationID		 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:Retaliation" );
	checkRetaliation	     = TheWindowManager->winGetWindowFromId( nullptr, checkRetaliationID);

	checkMaxCameraHeight = TheWindowManager->winGetWindowFromId(nullptr, checkMaxCameraHeightID);
	textEntryMaxCameraHeight = TheWindowManager->winGetWindowFromId(nullptr, textEntryMaxCameraHeightID);
	checkZoomFactor = TheWindowManager->winGetWindowFromId(nullptr, checkZoomFactorID);
	WinAdvancedSettings = TheWindowManager->winGetWindowFromId(nullptr, WinAdvancedSettingsID);
	checkCampaignGameplay60Fps =
		TheWindowManager->winGetWindowFromId(nullptr, checkCampaignGameplay60FpsID);
	checkCampaignCinematic60Fps =
		TheWindowManager->winGetWindowFromId(nullptr, checkCampaignCinematic60FpsID);
	checkSkirmish60Fps = TheWindowManager->winGetWindowFromId(nullptr, checkSkirmish60FpsID);
	checkChallenge60Fps = TheWindowManager->winGetWindowFromId(nullptr, checkChallenge60FpsID);
	checkShellMap60Fps = TheWindowManager->winGetWindowFromId(nullptr, checkShellMap60FpsID);
	comboBoxLayoutTheme = TheWindowManager->winGetWindowFromId(nullptr, comboBoxLayoutThemeID);
	// Reborn: Bind the custom control bar checkbox.
	checkUseCustomControlBar = TheWindowManager->winGetWindowFromId(nullptr, checkUseCustomControlBarID);
	checkShowCommunicatorButton =
		TheWindowManager->winGetWindowFromId(nullptr, checkShowCommunicatorButtonID);
	// Reborn: Bind the reserved accessibility toggle.
	checkShowShortcutsOnButtons =
		TheWindowManager->winGetWindowFromId(nullptr, checkShowShortcutsOnButtonsID);
	checkLegacyInfantryTextures = TheWindowManager->winGetWindowFromId(nullptr, checkLegacyInfantryTexturesID); // Reborn: Locate the texture toggle in the active layout.
	// Reborn: Bind the display toggles in both Generals and Zero Hour themes.
	checkShowHudClocks = TheWindowManager->winGetWindowFromId(nullptr, GetOptionsMenuChildKey("CheckShowHudClocks"));
	checkShowHudPerformance = TheWindowManager->winGetWindowFromId(nullptr, GetOptionsMenuChildKey("CheckShowHudPerformance"));

	//checkDoubleClickAttackMoveID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckDoubleClickAttackMove" );
	checkDoubleClickAttackMove   = TheWindowManager->winGetWindowFromId( nullptr, checkDoubleClickAttackMoveID );
	//sliderScrollSpeedID	   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderScrollSpeed" );
	sliderScrollSpeed		   = TheWindowManager->winGetWindowFromId( nullptr,  sliderScrollSpeedID);
	//comboBoxAntiAliasingID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxAntiAliasing" );
	comboBoxAntiAliasing   = TheWindowManager->winGetWindowFromId( nullptr, comboBoxAntiAliasingID );
	//comboBoxResolutionID   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxResolution" );
	comboBoxResolution     = TheWindowManager->winGetWindowFromId( nullptr, comboBoxResolutionID );
	//comboBoxDetailID			 = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ComboBoxDetail" );
	comboBoxDetail		   = TheWindowManager->winGetWindowFromId( nullptr, comboBoxDetailID );

	//checkLanguageFilterID  = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckLanguageFilter" );
	checkLanguageFilter    = TheWindowManager->winGetWindowFromId( nullptr, checkLanguageFilterID );
buttonFirewallRefreshID	= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonFirewallRefresh" );
buttonFirewallRefresh		= TheWindowManager->winGetWindowFromId( nullptr, buttonFirewallRefreshID);

#if ENABLE_GUI_HACKS
// TheSuperHackers @tweak 26/07/2026 The Send Delay feature was obsoleted because it only worked around
// a source port remapping bug in early 2000s Netgear firewalls. Hide the obsoleted UI element accordingly.
GameWindow *checkSendDelayLocal = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenu.wnd:CheckSendDelay"));

// Reborn: Check if we are using Generals theme to find the correct window, since the name of the window is different in that theme.
if (!checkSendDelayLocal)
checkSendDelayLocal = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenuGen.wnd:CheckSendDelay"));

if (checkSendDelayLocal)
	checkSendDelayLocal->winHide(TRUE);
#endif

//checkDrawAnchorID       = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxDrawAnchor" );
	checkDrawAnchor				 = TheWindowManager->winGetWindowFromId( nullptr, checkDrawAnchorID);
	//checkMoveAnchorID       = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxMoveAnchor" );
	checkMoveAnchor				 = TheWindowManager->winGetWindowFromId( nullptr, checkMoveAnchorID);

	// Replay camera
	//checkSaveCameraID      = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxSaveCamera" );
	checkSaveCamera        = TheWindowManager->winGetWindowFromId( nullptr, checkSaveCameraID );
	//checkUseCameraID       = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBoxUseCamera" );
	checkUseCamera         = TheWindowManager->winGetWindowFromId( nullptr, checkUseCameraID );

//	// Speakers and 3-D Audio
//	checkAudioSurroundID   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckAudioSurround" );
//	checkAudioSurround     = TheWindowManager->winGetWindowFromId( nullptr, checkAudioSurroundID );
//	checkAudioHardwareID   = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckAudioHardware" );
//	checkAudioHardware     = TheWindowManager->winGetWindowFromId( nullptr, checkAudioHardwareID );
//
	// Volume Controls
	//sliderMusicVolumeID    = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderMusicVolume" );
	sliderMusicVolume      = TheWindowManager->winGetWindowFromId( nullptr, sliderMusicVolumeID );
	//sliderSFXVolumeID      = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderSFXVolume" );
	sliderSFXVolume        = TheWindowManager->winGetWindowFromId( nullptr, sliderSFXVolumeID );
	//sliderVoiceVolumeID    = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderVoiceVolume" );
	sliderVoiceVolume      = TheWindowManager->winGetWindowFromId( nullptr, sliderVoiceVolumeID );
 	//sliderGammaID    = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:SliderGamma" );
 	sliderGamma      = TheWindowManager->winGetWindowFromId( nullptr, sliderGammaID );

//	checkBoxLowTextureDetailID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckLowTextureDetail" );
//	checkBoxLowTextureDetail      = TheWindowManager->winGetWindowFromId( nullptr, checkBoxLowTextureDetailID );

	//WinAdvancedDisplayID		= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:WinAdvancedDisplayOptions" );
	WinAdvancedDisplay      = TheWindowManager->winGetWindowFromId( nullptr, WinAdvancedDisplayID );

	//ButtonAdvancedAcceptID		= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonAdvanceAccept" );
	ButtonAdvancedAccept      = TheWindowManager->winGetWindowFromId( nullptr, ButtonAdvancedAcceptID );

	//ButtonAdvancedCancelID		= TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonAdvanceBack" );
	ButtonAdvancedCancel      = TheWindowManager->winGetWindowFromId( nullptr, ButtonAdvancedCancelID );

	//sliderTextureResolutionID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:LowResSlider" );
	sliderTextureResolution = TheWindowManager->winGetWindowFromId( nullptr, sliderTextureResolutionID );

	//check3DShadowsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:Check3DShadows" );
	check3DShadows   = TheWindowManager->winGetWindowFromId( nullptr, check3DShadowsID);

	//check2DShadowsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:Check2DShadows" );
	check2DShadows   = TheWindowManager->winGetWindowFromId( nullptr, check2DShadowsID);

	//checkCloudShadowsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckCloudShadows" );
	checkCloudShadows   = TheWindowManager->winGetWindowFromId( nullptr, checkCloudShadowsID);

	//checkGroundLightingID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckGroundLighting" );
	checkGroundLighting   = TheWindowManager->winGetWindowFromId( nullptr, checkGroundLightingID);

	//checkSmoothWaterID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckSmoothWater" );
	checkSmoothWater   = TheWindowManager->winGetWindowFromId( nullptr, checkSmoothWaterID);

	//checkExtraAnimationsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckExtraAnimations" );
	checkExtraAnimations   = TheWindowManager->winGetWindowFromId( nullptr, checkExtraAnimationsID);

	//checkNoDynamicLodID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckNoDynamicLOD" );
	checkNoDynamicLod   = TheWindowManager->winGetWindowFromId( nullptr, checkNoDynamicLodID);

	//checkHeatEffectsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckHeatEffects" );
	checkHeatEffects   = TheWindowManager->winGetWindowFromId( nullptr, checkHeatEffectsID);

	//checkUnlockFpsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckUnlockFPS" );
	checkUnlockFps   = TheWindowManager->winGetWindowFromId( nullptr, checkUnlockFpsID);

	//checkBuildingOcclusionID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckBehindBuilding" );
	checkBuildingOcclusion   = TheWindowManager->winGetWindowFromId( nullptr, checkBuildingOcclusionID);

	//checkPropsID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:CheckShowProps" );
	checkProps   = TheWindowManager->winGetWindowFromId( nullptr, checkPropsID);

	//sliderParticleCapID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ParticleCapSlider" );
  sliderParticleCap = TheWindowManager->winGetWindowFromId( nullptr, sliderParticleCapID );

	checkAutomaticUpdateChecks =	TheWindowManager->winGetWindowFromId( nullptr,	checkAutomaticUpdateChecksID);

	if (WinAdvancedDisplay)
		WinAdvancedDisplay->winHide(TRUE);
	if (WinAdvancedSettings)
		WinAdvancedSettings->winHide(TRUE);

	GameWindow* advancedUpdateButton =
		TheWindowManager->winGetWindowFromId(nullptr, GetOptionsMenuChildKey("ButtonCheckUpdates"));
	if (advancedUpdateButton)
		advancedUpdateButton->winEnable(!TheGameLogic->isInInteractiveGame());

	const Bool canChangeGameFps = !TheGameLogic->isInInteractiveGame();
	if (checkCampaignGameplay60Fps)
		checkCampaignGameplay60Fps->winEnable(canChangeGameFps);
	if (checkCampaignCinematic60Fps)
		checkCampaignCinematic60Fps->winEnable(canChangeGameFps);
	if (checkSkirmish60Fps)
		checkSkirmish60Fps->winEnable(canChangeGameFps);
	if (checkChallenge60Fps)
		checkChallenge60Fps->winEnable(canChangeGameFps);
	if (checkShellMap60Fps)
		checkShellMap60Fps->winEnable(canChangeGameFps);

	Color color =  GameMakeColor(255,255,255,255);

	initLabelVersion();

	// Choose an IP address, then initialize the IP combo box
	UnsignedInt selectedIP = pref->getLANIPAddress();

	UnicodeString str;
	IPEnumeration IPs;
	EnumeratedIP *IPlist = IPs.getAddresses();
	Int index;
	Int selectedIndex = -1;
	Int count = 0;
	GadgetComboBoxReset(comboBoxLANIP);
	while (IPlist)
	{
		count++;
		str.translate(IPlist->getIPstring());
		index = GadgetComboBoxAddEntry(comboBoxLANIP, str, color);
		GadgetComboBoxSetItemData(comboBoxLANIP, index, (void *)(IPlist->getIP()));
		if (selectedIP == IPlist->getIP())
		{
			selectedIndex = index;
		}
		IPlist = IPlist->getNext();
	}
	if (selectedIndex >= 0)
	{
		GadgetComboBoxSetSelectedPos(comboBoxLANIP, selectedIndex);
	}
	else
	{
		GadgetComboBoxSetSelectedPos(comboBoxLANIP, 0);
		if (IPs.getAddresses())
		{
			pref->setLANIPAddress(IPs.getAddresses()->getIPstring());
		}
	}

	// And now the GameSpy one
	if (comboBoxOnlineIP)
	{
		UnsignedInt selectedIP = pref->getOnlineIPAddress();
		UnicodeString str;
		IPEnumeration IPs;
		EnumeratedIP *IPlist = IPs.getAddresses();
		Int index;
		Int selectedIndex = -1;
		Int count = 0;
		GadgetComboBoxReset(comboBoxOnlineIP);
		while (IPlist)
		{
			count++;
			str.translate(IPlist->getIPstring());
			index = GadgetComboBoxAddEntry(comboBoxOnlineIP, str, color);
			GadgetComboBoxSetItemData(comboBoxOnlineIP, index, (void *)(IPlist->getIP()));
			if (selectedIP == IPlist->getIP())
			{
				selectedIndex = index;
			}
			IPlist = IPlist->getNext();
		}
		if (selectedIndex >= 0)
		{
			GadgetComboBoxSetSelectedPos(comboBoxOnlineIP, selectedIndex);
		}
		else
		{
			GadgetComboBoxSetSelectedPos(comboBoxOnlineIP, 0);
			if (IPs.getAddresses())
			{
				pref->setOnlineIPAddress(IPs.getAddresses()->getIPstring());
			}
		}
	}

// HTTP Proxy
GameWindow* textEntryHTTPProxy = TheWindowManager->winGetWindowFromId(nullptr, GetOptionsMenuChildKey("TextEntryHTTPProxy"));

#if ENABLE_GUI_HACKS
// TheSuperHackers @tweak 26/07/2026 The http proxy feature was obsoleted because it did nothing for the UDP game traffic or match sockets.
// Hide the relevant obsoleted UI elements accordingly.

	if (textEntryHTTPProxy)
		textEntryHTTPProxy->winHide(TRUE);

	//NameKeyType staticTextHTTPProxyID = TheNameKeyGenerator->nameToKey("OptionsMenu.wnd:StaticTextHTTPProxy");
	//GameWindow *staticTextHTTPProxy = TheWindowManager->winGetWindowFromId(nullptr, staticTextHTTPProxyID);
	GameWindow* staticTextHTTPProxy =	TheWindowManager->winGetWindowFromId(nullptr,	GetOptionsMenuChildKey("StaticTextHTTPProxy"));
	if (staticTextHTTPProxy)
		staticTextHTTPProxy->winHide(TRUE);
#endif

	// Firewall Port Override
	//GameWindow *textEntryFirewallPortOverride = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("OptionsMenu.wnd:TextEntryFirewallPortOverride"));
	GameWindow* textEntryFirewallPortOverride = TheWindowManager->winGetWindowFromId(nullptr, GetOptionsMenuChildKey("TextEntryFirewallPortOverride"));
	if (textEntryFirewallPortOverride)
	{
			UnicodeString uStr;
			if (TheGlobalData->m_firewallPortOverride != 0)
			{	AsciiString aStr;
				aStr.format("%d",TheGlobalData->m_firewallPortOverride);
				uStr.translate(aStr);
			}
			GadgetTextEntrySetText(textEntryFirewallPortOverride,uStr);
	}

	// Max Camera Height

	UserPreferences rebornPreferences;
	LoadRebornOmegaPreferences(rebornPreferences);

	// Reborn: Only an explicit valid "no" reveals IPs; missing or malformed values default to hidden.
	s_optionsHideIP = rebornPreferences["HideIP"] != "no";
	if (rebornPreferences["HideIP"] != "yes" && rebornPreferences["HideIP"] != "no")
	{
		rebornPreferences["HideIP"] = "yes";
		WriteRebornOmegaPreferences(rebornPreferences);
	}
	RefreshOptionsIPVisibility();

	Bool useCustomMaxCameraHeight =
		(rebornPreferences["UseCustomMaxCameraHeight"] == "yes");

	if (checkMaxCameraHeight)
		GadgetCheckBoxSetChecked(checkMaxCameraHeight, useCustomMaxCameraHeight);

	if (textEntryMaxCameraHeight)
	{
		UnicodeString uStr;
		AsciiString aStr;

		if (useCustomMaxCameraHeight &&
			!rebornPreferences["MaxCameraHeight"].isEmpty())
		{
			aStr = rebornPreferences["MaxCameraHeight"];
		}
		else
		{
			aStr.format("%.0f", 310.0f);
		}

		uStr.translate(aStr);
		GadgetTextEntrySetText(textEntryMaxCameraHeight, uStr);
		textEntryMaxCameraHeight->winEnable(useCustomMaxCameraHeight);
	}

	Bool useZoomFactor =
		(rebornPreferences["UseMiddleMouseCameraZoomOut"] == "yes");

	if (checkZoomFactor)
		GadgetCheckBoxSetChecked(checkZoomFactor, useZoomFactor);

	const Bool showCommunicatorButton = rebornPreferences["ShowCommunicatorButton"] != "no";
	if (checkShowCommunicatorButton)
		GadgetCheckBoxSetChecked(checkShowCommunicatorButton, showCommunicatorButton);
	// Reborn: Missing or invalid entries from older versions fall back to disabled.
	const Bool showShortcutsOnButtons = rebornPreferences["ShowShortcutsOnButtons"] == "yes";
	// Reborn: Display the actual renderer state, including startup fallback when original assets are unavailable.
	if (checkLegacyInfantryTextures)
		GadgetCheckBoxSetChecked(checkLegacyInfantryTextures, GetLegacyInfantryTextures());
	syncHudCounterCheckboxes(); // Reborn: Initialize from the accepted values after binding the active layout.
	if (checkShowShortcutsOnButtons)
		GadgetCheckBoxSetChecked(checkShowShortcutsOnButtons, showShortcutsOnButtons);

	Bool campaignGameplay60Fps = rebornPreferences["CampaignGameplay60FPS"] == "yes";
	Bool campaignCinematic60Fps = rebornPreferences["CampaignCinematic60FPS"] == "yes";
	Bool skirmish60Fps = rebornPreferences["Skirmish60FPS"] == "yes";
	Bool challenge60Fps = rebornPreferences["Challenge60FPS"] == "yes";
	Bool shellMap60Fps = rebornPreferences["ShellMap60FPS"] == "yes";
	if (checkCampaignGameplay60Fps)
		GadgetCheckBoxSetChecked(checkCampaignGameplay60Fps, campaignGameplay60Fps);
	if (checkCampaignCinematic60Fps)
		GadgetCheckBoxSetChecked(checkCampaignCinematic60Fps, campaignCinematic60Fps);
	if (checkSkirmish60Fps)
		GadgetCheckBoxSetChecked(checkSkirmish60Fps, skirmish60Fps);
	if (checkChallenge60Fps)
		GadgetCheckBoxSetChecked(checkChallenge60Fps, challenge60Fps);
	if (checkShellMap60Fps)
		GadgetCheckBoxSetChecked(checkShellMap60Fps, shellMap60Fps);

	// Reborn: Missing and invalid values intentionally select Default for upgraded and new users.
	populateLayoutThemeComboBox(rebornPreferences["LayoutTheme"]);
	// Reborn: Missing or invalid preferences default to disabled.
	// Reborn: Older preferences without this toggle safely keep the normal control bar.
	if (checkUseCustomControlBar)
		GadgetCheckBoxSetChecked(checkUseCustomControlBar, rebornPreferences["UseCustomControlBar"] == "yes");

	// populate anti aliasing modes
	AsciiString selectedAliasingMode = (*pref)["AntiAliasing"];
	GadgetComboBoxReset(comboBoxAntiAliasing);
	AsciiString temp;
	Int i=0;
	for (; i < OptionPreferences::AntiAliasingMode_Count; ++i)
	{
		temp.format("GUI:AntiAliasing%d", i);
		str = TheGameText->fetch( temp );
		index = GadgetComboBoxAddEntry(comboBoxAntiAliasing, str, color);
	}
	Int val = atoi(selectedAliasingMode.str());
	Int pos = 0;

	// TheSuperHackers @info We are converting from human readable value to comboBox entry position
	val = highestBit(val);

	if (val == WW3D::MULTISAMPLE_MODE_NONE)
		pos = OptionPreferences::AntiAliasingMode_OFF;
	else if (val == WW3D::MULTISAMPLE_MODE_2X)
		pos = OptionPreferences::AntiAliasingMode_MSAA_2X;
	else if (val == WW3D::MULTISAMPLE_MODE_4X)
		pos = OptionPreferences::AntiAliasingMode_MSAA_4X;
	else if (val == WW3D::MULTISAMPLE_MODE_8X)
		pos = OptionPreferences::AntiAliasingMode_MSAA_8X;

	if (val < 0 || val > WW3D::MULTISAMPLE_MODE_8X)
	{
		TheWritableGlobalData->m_antiAliasLevel = pos = 0;
	}
	GadgetComboBoxSetSelectedPos(comboBoxAntiAliasing, pos);

	// get resolution from saved preferences file
	AsciiString selectedResolution = (*pref) ["Resolution"];
	Int selectedXRes=DEFAULT_DISPLAY_WIDTH;
	Int selectedYRes=DEFAULT_DISPLAY_HEIGHT;
	Int selectedResIndex=-1;
	if (!selectedResolution.isEmpty())
	{
		//try to parse 2 integers out of string
		if (sscanf(selectedResolution.str(),"%d%d", &selectedXRes, &selectedYRes) != 2)
		{
			selectedXRes=DEFAULT_DISPLAY_WIDTH;
			selectedYRes=DEFAULT_DISPLAY_HEIGHT;
		}
	}

	// populate resolution modes
	GadgetComboBoxReset(comboBoxResolution);
	Int numResolutions = TheDisplay->getDisplayModeCount();
	UnsignedInt displayWidth = TheDisplay->getWidth();
	UnsignedInt displayHeight = TheDisplay->getHeight();

	for( i = 0; i < numResolutions; ++i )
	{	Int xres,yres,bitDepth;
		TheDisplay->getDisplayModeDescription(i,&xres,&yres,&bitDepth);
		str.format(L"%d x %d",xres,yres);
		GadgetComboBoxAddEntry( comboBoxResolution, str, color);
		// TheSuperHackers @bugfix xezon 12/06/2025 Now makes a selection with the active display resolution
		// instead of the resolution read from the Option Preferences, because the active display resolution
		// is the most relevant to make a selection with and the Option Preferences could be wrong.
		if ( xres == displayWidth && yres == displayHeight )
			selectedResIndex=i;
	}

	if (selectedResIndex == -1)
	{
		// TheSuperHackers @bugfix xezon 08/06/2025 Now adds the current resolution instead of defaulting to 800 x 600.
		// This avoids force changing the resolution when the user has set a custom resolution in the Option Preferences.
		Int xres = displayWidth;
		Int yres = displayHeight;
		str.format(L"%d x %d",xres,yres);
		GadgetComboBoxAddEntry( comboBoxResolution, str, color );
		selectedResIndex = GadgetComboBoxGetLength( comboBoxResolution ) - 1;
	}

	GadgetComboBoxSetSelectedPos( comboBoxResolution, selectedResIndex );

	// set the display detail
	// TheSuperHackers @tweak xezon 24/09/2025 The Detail Combo Box now has the same value order as StaticGameLODLevel for simplicity.
	// TheSuperHackers @feature xezon 24/09/2025 The Detail Combo Box now has a new options for "Very High".
	GadgetComboBoxReset(comboBoxDetail);
#if ENABLE_GUI_HACKS
	// TheSuperHackers @tweak xezon 24/09/2025 Show max 4 rows because with the original layout it cannot possibly show 5.
	GadgetComboBoxSetMaxDisplay(comboBoxDetail, 4);
#endif
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:Low"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:Medium"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:High"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->FETCH_OR_SUBSTITUTE("GUI:VeryHigh", L"Very High"), color);
	GadgetComboBoxAddEntry(comboBoxDetail, TheGameText->fetch("GUI:Custom"), color);
	static_assert(STATIC_GAME_LOD_COUNT == 5, "Wrong combo box count");

	//Check if level was never set and default to setting most suitable for system.
	if (TheGameLODManager->getStaticLODLevel() == STATIC_GAME_LOD_UNKNOWN)
	{
		TheGameLODManager->setStaticLODLevel(TheGameLODManager->getRecommendedStaticLODLevel());
	}

	GadgetComboBoxSetSelectedPos(comboBoxDetail, (Int)TheGameLODManager->getStaticLODLevel());

	GadgetSliderSetPosition( sliderTextureResolution, 2-WW3D::Get_Texture_Reduction());

	GadgetCheckBoxSetChecked( check3DShadows, TheGlobalData->m_useShadowVolumes);

	GadgetCheckBoxSetChecked( check2DShadows, TheGlobalData->m_useShadowDecals);

	GadgetCheckBoxSetChecked( checkCloudShadows, TheGlobalData->m_useCloudMap);

	GadgetCheckBoxSetChecked( checkGroundLighting, TheGlobalData->m_useLightMap);

	GadgetCheckBoxSetChecked( checkSmoothWater, TheGlobalData->m_showSoftWaterEdge);

	GadgetCheckBoxSetChecked( checkExtraAnimations, !TheGlobalData->m_useDrawModuleLOD);

	GadgetCheckBoxSetChecked( checkNoDynamicLod, !TheGlobalData->m_enableDynamicLOD);

	GadgetCheckBoxSetChecked( checkHeatEffects, TheGlobalData->m_useHeatEffects);

	GadgetCheckBoxSetChecked( checkUnlockFps, !TheGlobalData->m_useFpsLimit);

	GadgetCheckBoxSetChecked( checkBuildingOcclusion, TheGlobalData->m_enableBehindBuildingMarkers);

	GadgetCheckBoxSetChecked( checkProps, TheGlobalData->m_useTrees);
	//checkProps->winEnable(false);	//gray out the option for now.

	GadgetSliderSetPosition( sliderParticleCap, TheGlobalData->m_maxParticleCount );

	//set language filter
	AsciiString languageFilter = (*pref)["LanguageFilter"];
	if (languageFilter == "true" )
	{
		GadgetCheckBoxSetChecked( checkLanguageFilter, true);
		TheWritableGlobalData->m_languageFilterPref = true;
	}
	else
	{
		GadgetCheckBoxSetChecked( checkLanguageFilter, false);
		TheWritableGlobalData->m_languageFilterPref = false;
	}

	//set replay camera
	if (pref->saveCameraInReplays())
	{
		GadgetCheckBoxSetChecked( checkSaveCamera, true);
		TheWritableGlobalData->m_saveCameraInReplay = true;
	}
	else
	{
		GadgetCheckBoxSetChecked( checkSaveCamera, false);
		TheWritableGlobalData->m_saveCameraInReplay = false;
	}
	if (pref->useCameraInReplays())
	{
		GadgetCheckBoxSetChecked( checkUseCamera, true);
		TheWritableGlobalData->m_useCameraInReplay = true;
	}
	else
	{
		GadgetCheckBoxSetChecked( checkUseCamera, false);
		TheWritableGlobalData->m_useCameraInReplay = false;
	}

	//set scroll options
	AsciiString test = (*pref)["DrawScrollAnchor"];
	DEBUG_LOG(("DrawScrollAnchor == [%s]", test.str()));
	if (test == "yes" || (test.isEmpty() && TheInGameUI->getDrawRMBScrollAnchor()))
	{
		GadgetCheckBoxSetChecked( checkDrawAnchor, true);
		TheInGameUI->setDrawRMBScrollAnchor(true);
	}
	else
	{
		GadgetCheckBoxSetChecked( checkDrawAnchor, false);
		TheInGameUI->setDrawRMBScrollAnchor(false);
	}
	test = (*pref)["MoveScrollAnchor"];
	DEBUG_LOG(("MoveScrollAnchor == [%s]", test.str()));
	if (test == "yes" || (test.isEmpty() && TheInGameUI->getMoveRMBScrollAnchor()))
	{
		GadgetCheckBoxSetChecked( checkMoveAnchor, true);
		TheInGameUI->setMoveRMBScrollAnchor(true);
	}
	else
	{
		GadgetCheckBoxSetChecked( checkMoveAnchor, false);
		TheInGameUI->setMoveRMBScrollAnchor(false);
	}

//	// Audio Init shiznat
//	GadgetCheckBoxSetChecked(checkAudioHardware, TheAudio->getHardwareAccelerated());
//	GadgetCheckBoxSetChecked(checkAudioSurround, TheAudio->getSpeakerSurround());

	// set the mouse mode
	GadgetCheckBoxSetChecked(checkAlternateMouse, TheGlobalData->m_useAlternateMouse);
	GadgetCheckBoxSetChecked(checkRetaliation, TheGlobalData->m_clientRetaliationModeEnabled);
	GadgetCheckBoxSetChecked( checkDoubleClickAttackMove, TheGlobalData->m_doubleClickAttackMove );

	if (checkAutomaticUpdateChecks)
	{
		GadgetCheckBoxSetChecked(
			checkAutomaticUpdateChecks,
			GetRebornOmegaAutomaticUpdateChecksEnabled());
	}

	// set scroll speed slider
	// TheSuperHackers @tweak xezon 11/07/2025 No longer sets the slider position if the user setting
	// is set beyond the slider limits. This gives the user more freedom to customize the scroll
	// speed. The slider value remains 0.
	Int scrollPos = (Int)(TheGlobalData->m_keyboardScrollFactor*100.0f);
	Int scrollMin, scrollMax;
	GadgetSliderGetMinMax( sliderScrollSpeed, &scrollMin, &scrollMax );
	if (scrollPos >= scrollMin && scrollPos <= scrollMax)
	{
		GadgetSliderSetPosition( sliderScrollSpeed, scrollPos );
	}
	DEBUG_LOG(("Scroll Speed %d", scrollPos));

 	// set volume sliders

	// set music volume slider
	GadgetSliderSetPosition( sliderMusicVolume, REAL_TO_INT(pref->getMusicVolume()) );

	//set SFX volume slider
	Real maxVolume = std::max(pref->get3DSoundVolume(), pref->getSoundVolume());
	GadgetSliderSetPosition( sliderSFXVolume, REAL_TO_INT( maxVolume ) );

	//set voice volume slider
	GadgetSliderSetPosition( sliderVoiceVolume, REAL_TO_INT(pref->getSpeechVolume()) );

	// set the gamma slider
 	GadgetSliderSetPosition( sliderGamma, REAL_TO_INT(pref->getGammaValue()) );

	// show menu
	layout->hide( FALSE );

	// set keyboard focus to main parent
	//NameKeyType parentID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:OptionsMenuParent" );
	NameKeyType parentID = GetOptionsMenuChildKey("OptionsMenuParent");
	GameWindow *parent = TheWindowManager->winGetWindowFromId( nullptr, parentID );
	TheWindowManager->winSetFocus( parent );

	if( (TheGameLogic->isInGame() && TheGameLogic->getGameMode() != GAME_SHELL) || TheGameSpyInfo )
	{
		// disable controls that you can't change the options for in game
		//comboBoxLANIP->winEnable(FALSE);
		if (comboBoxLANIP)
			comboBoxLANIP->winEnable(FALSE);

		if (comboBoxOnlineIP)
			comboBoxOnlineIP->winEnable(FALSE);

		//buttonFirewallRefresh->winEnable(FALSE);
		if (buttonFirewallRefresh)
			buttonFirewallRefresh->winEnable(FALSE);

		if (comboBoxDetail)
			comboBoxDetail->winEnable(FALSE);

		if (comboBoxResolution)
			comboBoxResolution->winEnable(FALSE);

		if (textEntryFirewallPortOverride)
			textEntryFirewallPortOverride->winEnable(FALSE);

//		if (checkAudioSurround)
//			checkAudioSurround->winEnable(FALSE);
//
//		if (checkAudioHardware)
//			checkAudioHardware->winEnable(FALSE);

		GameMode mode = TheGameLogic->getGameMode();

		// Reborn: Replay viewers and network observers may adjust their local camera height.
		if (!CanUseRebornPersonalCameraHeight())
		{
			if (checkMaxCameraHeight)
				checkMaxCameraHeight->winEnable(FALSE);

			if (textEntryMaxCameraHeight)
				textEntryMaxCameraHeight->winEnable(FALSE);
		}

		if ((mode == GAME_LAN || mode == GAME_INTERNET || mode == GAME_REPLAY) && checkZoomFactor)
			checkZoomFactor->winEnable(FALSE);

	}

	TheWindowManager->winSetModal(parent);
	ignoreSelected = FALSE;
}

//-------------------------------------------------------------------------------------------------
/** options menu shutdown method */
//-------------------------------------------------------------------------------------------------
void OptionsMenuShutdown( WindowLayout *layout, void *userData )
{
	DEBUG_LOG(("OptionsMenuShutdown\n"));
/* moved into the back button stuff
	if (pref)
	{
		pref->write();
		delete pref;
		pref = nullptr;
	}

	comboBoxIP = nullptr;

	// hide menu
	layout->hide( TRUE );

	// our shutdown is complete
	TheShell->shutdownComplete( layout );
*/

}

static std::string s_pendingRebornOmegaUpdateUrl;

static void DestroyRebornOmegaOldCheckingWindow()
{
	if (!s_rebornOmegaOldCheckingWindow)
		return;

	TheWindowManager->winDestroy(
		s_rebornOmegaOldCheckingWindow);

	s_rebornOmegaOldCheckingWindow = nullptr;
}

static void RebornOmegaCheckingWindowClosed()
{
	s_rebornOmegaCheckingWindow = nullptr;
}

static void SaveRebornOmegaAutomaticUpdatePreference()
{
	if (s_rebornOmegaAutomaticUpdateCheckBox &&
		GadgetCheckBoxIsChecked(
			s_rebornOmegaAutomaticUpdateCheckBox))
	{
		SetRebornOmegaAutomaticUpdateChecksEnabled(
			FALSE);
	}

	s_rebornOmegaAutomaticUpdateCheckBox =
		nullptr;
}


static void RebornOmegaAutomaticUpdateAccepted()
{
	SaveRebornOmegaAutomaticUpdatePreference();
	RebornOmegaUpdateAccepted();
}

static void RebornOmegaAutomaticUpdateDeclined()
{
	SaveRebornOmegaAutomaticUpdatePreference();
}

static void RebornOmegaUpdateAccepted()
{

	DestroyRebornOmegaOldCheckingWindow();

	std::string mirrorUrl;

	if (!ResolveRebornOmegaMirrorUrl(
		s_pendingRebornOmegaUpdateUrl,
		mirrorUrl))
	{
		MessageBoxOk(
			TheGameText->fetch("GUI:CheckForUpdates"),
			TheGameText->fetch("GUI:RebornOmegaDownloadLinkFailed"),
			nullptr);
		return;
	}

	if (!StartRebornOmegaInstallerDownload(mirrorUrl))
	{
		MessageBoxOk(
			TheGameText->fetch("GUI:CheckForUpdates"),
			TheGameText->fetch("GUI:RebornOmegaDownloadLinkFailed"),
			nullptr);
		return;
	}

	GameWindow* optionsMenuWindow =
		TheWindowManager->winGetWindowFromId(
			nullptr,
			GetOptionsMenuChildKey(""));

	if (optionsMenuWindow)
	{
		s_rebornOmegaDownloadTransitionPending = TRUE;

		TheTransitionHandler->setGroup(
			GetRebornOmegaMenusFadeTransitionGroup(),
			TRUE);

		TheTransitionHandler->reverse(
			GetRebornOmegaMenusFadeTransitionGroup());
	}
	else
	{
		TheShell->push(
			"Menus/DownloadMenuRO.wnd");
	}
}

Bool RebornOmegaUpdateAcceptedFromChangeLog(
	const std::string& downloadStartUrl)
{
	std::string mirrorUrl;

	if (!ResolveRebornOmegaMirrorUrl(
		downloadStartUrl,
		mirrorUrl))
	{
		MessageBoxOk(
			TheGameText->fetch(
				"GUI:CheckForUpdates"),
			TheGameText->fetch(
				"GUI:RebornOmegaDownloadLinkFailed"),
			nullptr);

		return FALSE;
	}

	if (!StartRebornOmegaInstallerDownload(
		mirrorUrl))
	{
		MessageBoxOk(
			TheGameText->fetch(
				"GUI:CheckForUpdates"),
			TheGameText->fetch(
				"GUI:RebornOmegaDownloadLinkFailed"),
			nullptr);

		return FALSE;
	}

	GameWindow* optionsMenuWindow =
		TheWindowManager->winGetWindowFromId(
			nullptr,
			GetOptionsMenuChildKey(""));

	if (optionsMenuWindow)
	{
		s_rebornOmegaDownloadTransitionPending =
			TRUE;

		TheTransitionHandler->setGroup(
			GetRebornOmegaMenusFadeTransitionGroup(),
			TRUE);

		TheTransitionHandler->reverse(
			GetRebornOmegaMenusFadeTransitionGroup());
	}

	return TRUE;
}

static void RebornOmegaUpdateResultClosed()
{
	DestroyRebornOmegaOldCheckingWindow();
}

static void RebornOmegaUpdateDeclined()
{
	DestroyRebornOmegaOldCheckingWindow();
}

static void RebornOmegaShowChangeLog()
{
	GameWindow* optionsMenuWindow =
		TheWindowManager->winGetWindowFromId(
			nullptr,
			GetOptionsMenuChildKey(""));

	Bool fromOptions =
		optionsMenuWindow != nullptr;

	SetChangeLogMessageBoxFromOptions(
		fromOptions);

	if (optionsMenuWindow)
	{
		optionsMenuWindow->winHide(TRUE);
		optionsMenuWindow->winEnable(FALSE);
	}

	ShowChangeLogMenuRO();
}

void ProcessRebornOmegaUpdateCheck(Bool automaticCheck)
{

	if (s_rebornOmegaConnectionErrorPending)
	{
		s_rebornOmegaConnectionErrorPending =
			FALSE;

		MessageBoxOk(
			TheGameText->fetch(
				"GUI:CheckForUpdates"),
			TheGameText->fetch(
				"GUI:UpdateConnectionFailed"),
			nullptr);

		return;
	}

	RebornOmegaUpdateCheckState state =
		GetRebornOmegaUpdateCheckState();

	if (state == REBORN_UPDATE_IDLE ||
		state == REBORN_UPDATE_CHECKING)
	{
		return;
	}

	if (s_rebornOmegaUpdateCheckIgnored)
	{
		s_rebornOmegaUpdateCheckIgnored = FALSE;
		FinishRebornOmegaUpdateCheck();
		return;
	}

	if (s_rebornOmegaCheckingWindow)
	{
		TheWindowManager->winUnsetModal(
			s_rebornOmegaCheckingWindow);

		TheWindowManager->winSetFocus(
			nullptr);

		s_rebornOmegaCheckingWindow->
			winHide(TRUE);

		s_rebornOmegaCheckingWindow->
			winEnable(FALSE);

		s_rebornOmegaOldCheckingWindow =
			s_rebornOmegaCheckingWindow;

		s_rebornOmegaCheckingWindow =
			nullptr;
	}

	if (state == REBORN_UPDATE_CONNECTION_FAILED)
	{
		FinishRebornOmegaUpdateCheck();

		DestroyRebornOmegaOldCheckingWindow();

		if (!automaticCheck)
		{
			MessageBoxOk(
				TheGameText->fetch(
					"GUI:CheckForUpdates"),
				TheGameText->fetch(
					"GUI:UpdateConnectionFailed"),
				nullptr);
		}

		return;
	}

	if (state == REBORN_UPDATE_DATA_INVALID)
	{
		FinishRebornOmegaUpdateCheck();

		if (!automaticCheck)
		{
			MessageBoxOk(
				TheGameText->fetch(
					"GUI:CheckForUpdates"),
				TheGameText->fetch(
					"GUI:UpdateDataInvalid"),
				nullptr);
		}

		return;
	}

	RebornOmegaVersionInfo latestVersion;

	if (!GetRebornOmegaUpdateCheckResult(latestVersion))
	{
		FinishRebornOmegaUpdateCheck();
		return;
	}

	FinishRebornOmegaUpdateCheck();

	UnicodeString latestVersionText;
	latestVersionText.translate(latestVersion.displayName.c_str());

	if (state == REBORN_UPDATE_UP_TO_DATE)
	{
		if (automaticCheck)
			return;

		UnicodeString message;

		message.format(
			TheGameText->fetch(
				"GUI:RebornOmegaUpToDate").str(),
			REBORN_OMEGA_VERSION_TEXT,
			latestVersionText.str());

		MessageBoxOkChangeLog(
			TheGameText->fetch(
				"GUI:CheckForUpdates"),
			message,
			nullptr,
			RebornOmegaShowChangeLog);

		return;
	}

	s_pendingRebornOmegaUpdateUrl =
		latestVersion.downloadStartUrl;

	SetRebornOmegaDownloadDisplayName(
		latestVersion.displayName);

	UnicodeString message;
	message.format(
		TheGameText->fetch("GUI:RebornOmegaUpdateAvailable").str(),
		REBORN_OMEGA_VERSION_TEXT,
		latestVersionText.str());

	UnicodeString messageTitle;

	if (automaticCheck)
	{
		messageTitle =
			TheGameText->fetch(
				"GUI:RebornOmegaNewVersionAvailable");
	}
	else
	{
		messageTitle =
			TheGameText->fetch(
				"GUI:CheckForUpdates");
	}

	if (automaticCheck)
	{
		GameWindow* messageBox =
			MessageBoxYesNoChangeLog(
				messageTitle,
				message,
				RebornOmegaAutomaticUpdateAccepted,
				RebornOmegaAutomaticUpdateDeclined,
				RebornOmegaShowChangeLog);

		AsciiString checkboxName;

		if (GetPopupMessageUsesRebornLayout())
		{
			checkboxName =
				"MessageBoxGen.wnd:"
				"CheckDisableAutomaticUpdateChecks";
		}
		else
		{
			checkboxName =
				"MessageBox.wnd:"
				"CheckDisableAutomaticUpdateChecks";
		}

		s_rebornOmegaAutomaticUpdateCheckBox =
			TheWindowManager->winGetWindowFromId(
				messageBox,
				TheNameKeyGenerator->nameToKey(
					checkboxName));

		if (s_rebornOmegaAutomaticUpdateCheckBox)
		{
			GadgetCheckBoxSetChecked(
				s_rebornOmegaAutomaticUpdateCheckBox,
				FALSE);

			s_rebornOmegaAutomaticUpdateCheckBox->
				winHide(FALSE);
		}
	}
	else
	{
		MessageBoxYesNoChangeLog(
			messageTitle,
			message,
			RebornOmegaUpdateAccepted,
			nullptr,
			RebornOmegaShowChangeLog);
	}
}

//-------------------------------------------------------------------------------------------------
/** options menu update method */
//-------------------------------------------------------------------------------------------------
void OptionsMenuUpdate( WindowLayout *layout, void *userData )
{
	// Reborn: Apply bar resources outside input callbacks, then reuse the theme refresh to keep Options in front.
	if (s_customControlBarRefreshPending)
	{
		s_customControlBarRefreshPending = FALSE;
		if (SetCustomControlBarSelection(s_pendingCustomControlBarEnabled))
		{
			if (TheControlBar) TheControlBar->refreshCustomAppearance();
			ResetDiplomacy();
			// Reborn: Only active-game quit menus depend on the bar; leave main-menu and online Options intact.
			if (TheGameLogic->isInGame() && !TheGameLogic->isInShellGame())
			{
				// Reborn: Keep any pending theme change, or retain the current concrete theme for a bar-only refresh.
				if (!s_layoutThemeRefreshPending)
					s_pendingGeneralsLayout = s_optionsMenuUsesRebornLayout;
				s_layoutThemeRefreshPending = TRUE;
			}
		}
	}

	if (s_layoutThemeRefreshPending)
	{
		s_layoutThemeRefreshPending = FALSE;
		// Reborn: The user remains in Options throughout this refresh; restore signaling automatically on return.
		RebornOptionsVisualRefreshScope visualRefreshScope;

		// Reborn: Preserve unsaved parent Options values while replacing its visual layout.
		saveOptions();

		WindowLayout* mainMenuLayout = TheShell->top();
		const Bool isActiveGame = TheGameLogic->isInGame() && !TheGameLogic->isInShellGame();
		const Bool isGameSpyOptionsOverlay = GameSpyIsOverlayOpen(GSOVERLAY_OPTIONS); // Reborn: Online Options is not owned by the Shell options cache.
		const Bool reloadMainMenu = !isActiveGame && mainMenuLayout &&
			(mainMenuLayout->getFilename().compareNoCase("Menus/MainMenu.wnd") == 0 ||
			 mainMenuLayout->getFilename().compareNoCase("Menus/MainMenuGen.wnd") == 0);
		const Bool reloadOnlineWelcome = !isActiveGame && mainMenuLayout &&
			mainMenuLayout->getFilename().compareNoCase("Menus/WOLWelcomeMenu.wnd") == 0; // Reborn: Rebuild the online welcome screen behind Options.
		// Reborn: The shell keeps MainMenu on its stack during a match; never reload it while gameplay is active.

		if (isGameSpyOptionsOverlay)
			GameSpyCloseOverlay(GSOVERLAY_OPTIONS, FALSE); // Reborn: Rebuild the GO-owned visual layout without signaling a real Options close.
		else
			DestroyOptionsLayout();
		if (isActiveGame)
		{
			// Reborn: Reapply the custom observer/replay bar in both theme directions, preserving its visibility and stage.
			if (UseCustomControlBar() && TheControlBar && TheControlBar->isObserverControlBarOn())
				TheControlBar->refreshCustomAppearance();
			RefreshQuitMenuLayoutTheme(); // Reborn: Keep the already-open quit menu synchronized with the new concrete theme.
			ResetDiplomacy(); // Reborn: Discard the cached in-game diplomacy layout so its next opening uses the selected theme.
		}

		if (reloadOnlineWelcome)
		{
			// Reborn: Re-theme the online welcome layout in place so its GO session and pending statistics requests remain alive.
			mainMenuLayout->destroyWindows();
			mainMenuLayout->load("Menus/WOLWelcomeMenu.wnd");
			mainMenuLayout->runInit(nullptr);
			mainMenuLayout->bringForward();
		}
		else if (reloadMainMenu)
		{
			TheShell->popImmediate(TRUE);
			TheShell->push(
				s_pendingGeneralsLayout ? "Menus/MainMenuGen.wnd" : "Menus/MainMenu.wnd",
				TRUE);
		}

		if (isGameSpyOptionsOverlay)
		{
			GameSpyOpenOverlay(GSOVERLAY_OPTIONS); // Reborn: Reopen online Options above the refreshed welcome layout.
			return;
		}

		SetOptionsMenuUsesRebornLayout(s_pendingGeneralsLayout);
		WindowLayout* refreshedOptions = TheShell->getOptionsLayout(TRUE, s_pendingGeneralsLayout);
		DEBUG_ASSERTCRASH(refreshedOptions != nullptr, ("Unable to refresh options menu layout"));
		if (refreshedOptions)
		{
			refreshedOptions->runInit();
			refreshedOptions->hide(FALSE);
			refreshedOptions->bringForward();
		}

		return;
	}

	if (IsChangeLogMenuROOptionsOverlayActive())
	{
		ChangeLogMenuROUpdate(
			nullptr,
			nullptr);

		return;
	}

	ProcessRebornOmegaUpdateCheck(
		IsRebornOmegaAutomaticUpdateCheckPending());

	if (IsChangeLogMessageBoxRestorePending(TRUE))
	{
		RestoreChangeLogMessageBox();
	}

	if (s_rebornOmegaDownloadTransitionPending)
	{
		if (!TheTransitionHandler->isFinished())
			return;

		s_rebornOmegaDownloadTransitionPending = FALSE;

		if (pref)
		{
			delete pref;
			pref = nullptr;
		}

		comboBoxLANIP = nullptr;
		comboBoxOnlineIP = nullptr;

		DestroyOptionsLayout();
		TheShell->push("Menus/DownloadMenuRO.wnd");
		return;
	}

	if (!checkMaxCameraHeight || !textEntryMaxCameraHeight)
		return;

	Bool enabled = GadgetCheckBoxIsChecked(checkMaxCameraHeight);
	Int value = 310;

	if (enabled)
	{
		UnicodeString uStr = GadgetTextEntryGetText(textEntryMaxCameraHeight);
		AsciiString aStr;
		aStr.translate(uStr);
		value = atoi(aStr.str());
	}

	if (enabled != lastOptionsMaxCameraHeightWasEnabled || value != lastOptionsMaxCameraHeightValue)
	{
		lastOptionsMaxCameraHeightWasEnabled = enabled;
		lastOptionsMaxCameraHeightValue = value;
		lastOptionsMaxCameraHeightEditTime = timeGetTime();
	}

	if (enabled && lastOptionsMaxCameraHeightEditTime != 0)
	{
		UnicodeString uStr = GadgetTextEntryGetText(textEntryMaxCameraHeight);
		AsciiString aStr;
		aStr.translate(uStr);

		if (aStr.getLength() >= 3 && timeGetTime() - lastOptionsMaxCameraHeightEditTime > 750)
		{
			lastOptionsMaxCameraHeightEditTime = 0;
			clampOptionsMaxCameraHeightText();
		}
	}
}

//-------------------------------------------------------------------------------------------------
/** Options menu input callback */
//-------------------------------------------------------------------------------------------------
WindowMsgHandledType OptionsMenuInput( GameWindow *window, UnsignedInt msg,
																			 WindowMsgData mData1, WindowMsgData mData2 )
{

	switch( msg )
	{

		// --------------------------------------------------------------------------------------------
		case GWM_CHAR:
		{
			UnsignedByte key = mData1;
			UnsignedByte state = mData2;

			switch( key )
			{

				// ----------------------------------------------------------------------------------------
				case KEY_ESC:
				{

					//
					// send a simulated selected event to the parent window of the
					// back/exit button
					//
					if( BitIsSet( state, KEY_STATE_UP ) )
					{
						//NameKeyType buttonID = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonBack" );
						NameKeyType buttonID = GetOptionsMenuChildKey("ButtonBack");
						if (WinAdvancedSettings && !WinAdvancedSettings->winIsHidden())
							buttonID = ButtonAdvancedSettingsBackID;
						else if (WinAdvancedDisplay && !WinAdvancedDisplay->winIsHidden())
							buttonID = ButtonAdvancedCancelID;
						GameWindow *button = TheWindowManager->winGetWindowFromId( window, buttonID );

						TheWindowManager->winSendSystemMsg( window, GBM_SELECTED,
																								(WindowMsgData)button, buttonID );

					}

					// don't let key fall through anywhere else
					return MSG_HANDLED;

				}

			}

		}

	}

	return MSG_IGNORED;

}

static void RebornOmegaUpdateCheckCanceled()
{
	s_rebornOmegaCheckingWindow = nullptr;
	s_rebornOmegaUpdateCheckIgnored = TRUE;
	CancelRebornOmegaUpdateCheck();
}

//-------------------------------------------------------------------------------------------------
/** options menu window system callback */
//-------------------------------------------------------------------------------------------------
WindowMsgHandledType OptionsMenuSystem( GameWindow *window, UnsignedInt msg,
																				WindowMsgData mData1, WindowMsgData mData2 )
{
	static NameKeyType buttonBack = NAMEKEY_INVALID;
	static NameKeyType buttonDefaults = NAMEKEY_INVALID;
	static NameKeyType buttonAccept = NAMEKEY_INVALID;
	static NameKeyType buttonReplayMenu = NAMEKEY_INVALID;
	static NameKeyType buttonKeyboardOptionsMenu = NAMEKEY_INVALID;
	static NameKeyType buttonAdvancedSettings = NAMEKEY_INVALID;
	static NameKeyType buttonCheckUpdates = NAMEKEY_INVALID; // Reborn: Mod update check button

	switch( msg )
	{

		// --------------------------------------------------------------------------------------------
		case GWM_CREATE:
		{

			// get ids for our children controls
			//buttonBack = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonBack" );
			//buttonDefaults = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonDefaults" );
			//buttonAccept = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonAccept" );
			//buttonKeyboardOptionsMenu = TheNameKeyGenerator->nameToKey( "OptionsMenu.wnd:ButtonKeyboardOptions" );
			buttonBack = GetOptionsMenuChildKey("ButtonBack");
			buttonDefaults = GetOptionsMenuChildKey("ButtonDefaults");
			buttonAccept = GetOptionsMenuChildKey("ButtonAccept");
			buttonKeyboardOptionsMenu = GetOptionsMenuChildKey("ButtonKeyboardOptions");
			buttonAdvancedSettings = GetOptionsMenuChildKey("ButtonAdvancedSettings");
			buttonCheckUpdates = GetOptionsMenuChildKey("ButtonCheckUpdates");

			break;

		}

		//---------------------------------------------------------------------------------------------
		case GWM_DESTROY:
		{

			break;

		}

		// --------------------------------------------------------------------------------------------
		case GWM_INPUT_FOCUS:
		{

			// if we're givin the opportunity to take the keyboard focus we must say we want it
			if( mData1 == TRUE )
				*(Bool *)mData2 = TRUE;

			return MSG_HANDLED;

		}

		//---------------------------------------------------------------------------------------------
		case GCM_SELECTED:
			{
				if(ignoreSelected)
					break;
				GameWindow *control = (GameWindow *)mData1;
				Int controlID = control->winGetWindowId();

				// Reborn: Selecting a different IP must not reveal it in the collapsed box.
				if (controlID == comboBoxLANIPID || controlID == comboBoxOnlineIPID)
				{
					RefreshOptionsIPVisibility();
					break;
				}

				if (controlID == comboBoxDetailID)
				{
					Int index;
					GadgetComboBoxGetSelectedPos( comboBoxDetail, &index );
					if(index != STATIC_GAME_LOD_CUSTOM)
						break;

					showAdvancedOptions();
				}
			break;
		}

		//---------------------------------------------------------------------------------------------
		case GBM_SELECTED:
		{
			if(ignoreSelected)
				break;
			GameWindow *control = (GameWindow *)mData1;
			Int controlID = control->winGetWindowId();

			// Reborn: Keep IPs hidden while the themed confirmation is pending or declined.
			if (controlID == GetOptionsMenuChildKey("CheckHideIP"))
			{
				if (GadgetCheckBoxIsChecked(control))
					SetOptionsHideIP(TRUE);
				else
				{
					RefreshOptionsIPVisibility();
					SetPopupMessageUsesRebornLayout(s_optionsMenuUsesRebornLayout);
					MessageBoxYesNo(TheGameText->fetch("GUI:ShowIPTitle"),
						TheGameText->fetch("GUI:ConfirmShowIP"), ConfirmOptionsIPReveal, nullptr);
				}
			}
			else if( controlID == buttonBack )
			{
				// go back one screen
				//TheShell->pop();

				delete pref;
				pref = nullptr;

				comboBoxLANIP = nullptr;
				comboBoxOnlineIP = nullptr;

				if(GameSpyIsOverlayOpen(GSOVERLAY_OPTIONS))
					GameSpyCloseOverlay(GSOVERLAY_OPTIONS);
				else
				{
					DestroyOptionsLayout();
				}

			}
			else if (controlID == buttonAccept )
			{
				saveOptions();

				if (pref)
				{
					pref->write();
					delete pref;
					pref = nullptr;
				}

				comboBoxLANIP = nullptr;
				comboBoxOnlineIP = nullptr;

				if(!TheGameLogic->isInGame() || TheGameLogic->isInShellGame())
					destroyQuitMenu(); // if we're in a game, the change res then enter the same kind of game, we nee the quit menu to be gone.


				if(GameSpyIsOverlayOpen(GSOVERLAY_OPTIONS))
					GameSpyCloseOverlay(GSOVERLAY_OPTIONS);
				else
				{
					DestroyOptionsLayout();
					if (dispChanged)
					{
						DoResolutionDialog();
					}
				}

			}
			else if (controlID == buttonDefaults )
			{
				setDefaults();
			}
			else if (controlID == buttonAdvancedSettings)
			{
				showAdvancedSettings();
			}
			else if (controlID == buttonCheckUpdates)
			{
				if (GetRebornOmegaUpdateCheckState() == REBORN_UPDATE_CHECKING)
					break;

				if (!StartRebornOmegaUpdateCheck(REBORN_OMEGA_BUILD_RANK))
				//if (!StartRebornOmegaUpdateCheck(10399))
				{
					MessageBoxOk(
						TheGameText->fetch("GUI:CheckForUpdates"),
						TheGameText->fetch("GUI:UpdateConnectionFailed"),
						nullptr);
					break;
				}

				s_rebornOmegaUpdateCheckIgnored = FALSE;

				s_rebornOmegaCheckingWindow = MessageBoxCancel(
					TheGameText->fetch("GUI:CheckForUpdates"),
					TheGameText->fetch("GUI:CheckingForUpdates"),
					RebornOmegaUpdateCheckCanceled);
			}
			else if (controlID == ButtonAdvancedAcceptID )
			{
				acceptAdvancedOptions();

			}
			else if (controlID == ButtonAdvancedCancelID )
			{
				cancelAdvancedOptions();
			}
			else if (controlID == ButtonAdvancedSettingsDefaultsID)
			{
				setAdvancedSettingsDefaults();
			}
			else if (controlID == ButtonAdvancedSettingsAcceptID)
			{
				acceptAdvancedSettings();
			}
			else if (controlID == ButtonAdvancedSettingsBackID)
			{
				cancelAdvancedSettings();
			}
			else if ( controlID == buttonKeyboardOptionsMenu )
			{
				//TheShell->push( "Menus/KeyboardOptionsMenu.wnd" );
				TheShell->push(GetOptionsMenuLayoutPath());
			}
			else if (controlID == checkMaxCameraHeightID)
			{
				Bool enabled = GadgetCheckBoxIsChecked(checkMaxCameraHeight);

				if (textEntryMaxCameraHeight)
				{
					// Reborn: Release the camera text entry before disabling it so the caret and keyboard input cannot remain active.
					if (!enabled)
					{
						if (TheWindowManager->winGetFocus() == textEntryMaxCameraHeight)
							TheWindowManager->winSetFocus(nullptr);
						lastOptionsMaxCameraHeightEditTime = 0;
					}

					UnicodeString uStr;
					AsciiString aStr;

					UserPreferences rebornPreferences;
					LoadRebornOmegaPreferences(rebornPreferences);

					if (enabled && !rebornPreferences["MaxCameraHeight"].isEmpty())
						aStr = rebornPreferences["MaxCameraHeight"];
					else
						aStr.format("%d", 310); // Reborn: A disabled height field displays the same standard 310 limit as online.

					uStr.translate(aStr);
					GadgetTextEntrySetText(textEntryMaxCameraHeight, uStr);
					textEntryMaxCameraHeight->winEnable(enabled); // Reborn: Normalize the visible value before disabling input.
				}
			}
			else if(controlID == checkDrawAnchorID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheInGameUI->setDrawRMBScrollAnchor(true);
          	(*pref)["DrawScrollAnchor"] = "yes";
        }
				else
        {
          	TheInGameUI->setDrawRMBScrollAnchor(false);
          	(*pref)["DrawScrollAnchor"] = "no";
        }
      }
			else if(controlID == checkMoveAnchorID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheInGameUI->setMoveRMBScrollAnchor(true);
          	(*pref)["MoveScrollAnchor"] = "yes";
        }
				else
        {
          	TheInGameUI->setMoveRMBScrollAnchor(false);
          	(*pref)["MoveScrollAnchor"] = "no";
        }
      }
			else if(controlID == checkSaveCameraID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheWritableGlobalData->m_saveCameraInReplay = true;
          	(*pref)["SaveCameraInReplays"] = "yes";
        }
				else
        {
          	TheWritableGlobalData->m_saveCameraInReplay = false;
          	(*pref)["SaveCameraInReplays"] = "no";
        }
      }
			else if(controlID == checkUseCameraID )
      {
        if( GadgetCheckBoxIsChecked( control ) )
        {
          	TheWritableGlobalData->m_useCameraInReplay = true;
          	(*pref)["UseCameraInReplays"] = "yes";
        }
				else
        {
          	TheWritableGlobalData->m_useCameraInReplay = false;
          	(*pref)["UseCameraInReplays"] = "no";
        }
      }
			else if (controlID == buttonFirewallRefreshID)
			{
				// setting the behavior to unknown will force the firewall helper to detect the firewall behavior
				// the next time we log into gamespy/WOL/whatever.
				char num[16];
				num[0] = 0;
				TheWritableGlobalData->m_firewallBehavior = FirewallHelperClass::FIREWALL_TYPE_UNKNOWN;
				itoa(TheGlobalData->m_firewallBehavior, num, 10);
				AsciiString numstr;
				numstr = num;
				(*pref)["FirewallBehavior"] = numstr;
			}
			break;

		}

		default:
			return MSG_IGNORED;

	}

	return MSG_HANDLED;

}
