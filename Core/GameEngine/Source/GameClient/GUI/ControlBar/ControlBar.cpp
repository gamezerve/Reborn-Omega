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

// FILE: ControlBar.cpp ///////////////////////////////////////////////////////////////////////////
// Author: Colin Day, March 2002
// Desc:   Context sensitive command interface
///////////////////////////////////////////////////////////////////////////////////////////////////

// USER INCLUDES //////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine
#include "Common/CustomControlBar.h" // Reborn: Select fixed built-in control bar layouts.
#define DEFINE_GUI_COMMAND_NAMES
#define DEFINE_COMMAND_OPTION_NAMES
#define DEFINE_WEAPONSLOTTYPE_NAMES
#define DEFINE_RADIUSCURSOR_NAMES

#include "Common/ActionManager.h"
#include "Common/FramePacer.h"
#include "Common/GameType.h"
#include "Common/MultiplayerSettings.h"
#include "Common/NameKeyGenerator.h"
#include "Common/Override.h"
#include "Common/PlayerTemplate.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/ProductionPrerequisite.h"
#include "Common/RebornLog.h"
#include "Common/SpecialPower.h"
#include "Common/ThingTemplate.h"
#include "Common/ThingFactory.h"
#include "Common/Upgrade.h"
#include "Common/Recorder.h"
#include "Common/BuildAssistant.h"
#include "Common/RebornOmegaPreferences.h"
#include "Common/UserPreferences.h"

#include "GameClient/DisconnectMenu.h"
#include "GameClient/CampaignManager.h" // Reborn: Select the themed money-transfer popup.
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/Module/ProductionUpdate.h"
#include "GameLogic/Module/OCLUpdate.h"
#include "GameLogic/Module/BattlePlanUpdate.h"
#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Module/SpecialPowerModule.h"
#include "GameLogic/Module/StealthUpdate.h"
#include "GameLogic/Module/RebuildHoleBehavior.h"
#include "GameLogic/ScriptEngine.h"
#include "GameLogic/Module/MaxHealthUpgrade.h"
#include "GameLogic/Module/ActiveBody.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/LocomotorSet.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/VictoryConditions.h"

#if !RTS_GENERALS
#include "GameLogic/Module/CommandSetUpgrade.h"
#endif

#include "GameClient/AnimateWindowManager.h"
#include "GameClient/ControlBar.h"
#include "GameClient/ControlBarScheme.h"
#include "GameClient/Drawable.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GameClient.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/GameText.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetProgressBar.h"
#include "GameClient/GadgetSlider.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GadgetTextEntry.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Image.h"
#include "GameClient/Mouse.h"
#include "GameClient/Shell.h"
#include "GameClient/WindowVideoManager.h"
#include "GameClient/ControlBarResizer.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/HotKey.h"
#include "GameClient/GameWindowTransitions.h"
#include "GameClient/GUICallbacks.h"

#include "GameNetwork/GameInfo.h"
#include "GameNetwork/GameSpyOverlay.h"


#include "GameLogic/Reborn/ImageUpgradeReborn.h"

#include <Utility/algorithm_adapter.h>


// PUBLIC /////////////////////////////////////////////////////////////////////////////////////////
ControlBar *TheControlBar = nullptr;

const Image* ControlBar::m_rankVeteranIcon	= nullptr;
const Image* ControlBar::m_rankEliteIcon		= nullptr;
const Image* ControlBar::m_rankHeroicIcon		= nullptr;

///////////////////////////////////////////////////////////////////////////////////////////////////
// CommandButton //////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

UnicodeString ControlBar::getSidePrefixedThingName(const ThingTemplate* thingTemplate, Bool compact)
{
	if (!thingTemplate)
		return UnicodeString::TheEmptyString;

	UnicodeString name;

	if (!thingTemplate->getDisplayName().isEmpty())
		name = thingTemplate->getDisplayName();
	else
		name.translate(thingTemplate->getName());

	UnicodeString sidePrefix;
	const AsciiString& rawSide = thingTemplate->getDefaultOwningSide();

	if (rawSide.compareNoCase("America") == 0)
		sidePrefix = L"USA";
	else if (rawSide.compareNoCase("AmericaSuperWeaponGeneral") == 0)
		sidePrefix = L"SupW";
	else if (rawSide.compareNoCase("AmericaLaserGeneral") == 0)
		sidePrefix = L"Laser";
	else if (rawSide.compareNoCase("AmericaAirForceGeneral") == 0)
		sidePrefix = L"AirF";
	else if (rawSide.compareNoCase("GLA") == 0)
		sidePrefix = L"GLA";
	else if (rawSide.compareNoCase("GLAToxinGeneral") == 0)
		sidePrefix = L"Toxin";
	else if (rawSide.compareNoCase("GLADemolitionGeneral") == 0)
		sidePrefix = L"Demo";
	else if (rawSide.compareNoCase("GLAStealthGeneral") == 0)
		sidePrefix = L"Slth";
	else if (rawSide.compareNoCase("China") == 0)
		sidePrefix = L"China";
	else if (rawSide.compareNoCase("ChinaTankGeneral") == 0)
		sidePrefix = L"Tank";
	else if (rawSide.compareNoCase("ChinaInfantryGeneral") == 0)
		sidePrefix = L"Infa";
	else if (rawSide.compareNoCase("ChinaNukeGeneral") == 0)
		sidePrefix = L"Nuke";
	else if (rawSide.compareNoCase("Boss") == 0)
		sidePrefix = L"Boss";

	if (!sidePrefix.isEmpty())
	{
		sidePrefix.concat(compact ? L" " : L" - ");
		sidePrefix.concat(name);
		name = sidePrefix;
	}

	return name;
}

//-------------------------------------------------------------------------------------------------
// Reborn: Build the missing unit prerequisites with side prefixes. Alternatives from one
// "Object = A B" line are OR-ed and joined with CONTROLBAR:OrRequirement, while separate
// requirements stay comma separated, so players can tell "either" from "both".
//-------------------------------------------------------------------------------------------------
UnicodeString ControlBar::getSidePrefixedRequiresList(const ProductionPrerequisite* prereq, const Player* player)
{
	if (!prereq || !player)
		return UnicodeString::TheEmptyString;

	UnicodeString requiresList = prereq->getRequiresList(player);
	const Int unitCount = prereq->getNumUnitPrereqs();

	if (requiresList.isEmpty() || unitCount <= 0)
		return requiresList;

	std::vector<const ThingTemplate*> units(unitCount);
	std::vector<Int> ownCounts(unitCount, 0);

	for (Int i = 0; i < unitCount; ++i)
		units[i] = prereq->getUnitPrereq(i);

	// Same counting rules as ProductionPrerequisite::calcNumPrereqUnitsOwned.
	player->countObjectsByThingTemplate(unitCount, &units[0], false, &ownCounts[0]);

	UnicodeString orText;
	orText.format(L" %ls ", TheGameText->fetch("CONTROLBAR:OrRequirement").str());

	UnicodeString taggedList;
	Int groupStart = 0;

	while (groupStart < unitCount)
	{
		Int groupEnd = groupStart + 1;
		while (groupEnd < unitCount && prereq->isUnitPrereqOredWithPrevious(groupEnd))
			++groupEnd;

		Int groupOwned = 0;
		for (Int i = groupStart; i < groupEnd; ++i)
			groupOwned += ownCounts[i];

		if (groupOwned == 0)
		{
			UnicodeString groupText;

			for (Int i = groupStart; i < groupEnd; ++i)
			{
				if (!units[i])
					continue;

				if (!groupText.isEmpty())
					groupText.concat(orText);

				groupText.concat(getSidePrefixedThingName(units[i]));
			}

			if (!groupText.isEmpty())
			{
				if (!taggedList.isEmpty())
					taggedList.concat(L", ");

				taggedList.concat(groupText);
			}
		}

		groupStart = groupEnd;
	}

	// Keep the engine text when no unit group is missing (for example a science requirement).
	return taggedList.isEmpty() ? requiresList : taggedList;
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
const FieldParse CommandButton::s_commandButtonFieldParseTable[] =
{

	{ "Command",							CommandButton::parseCommand, nullptr, offsetof( CommandButton, m_command ) },
	{ "Options",							INI::parseBitString32,		   TheCommandOptionNames, offsetof( CommandButton, m_options ) },
	{ "MultiSelectEvacuate",  INI::parseBool,              nullptr, offsetof(CommandButton, m_multiSelectEvacuate) }, // Reborn: Data-driven opt-in; defaults to No.
	{ "Object",								INI::parseThingTemplate,		 nullptr, offsetof( CommandButton, m_thingTemplate ) },
	{ "Upgrade",							INI::parseUpgradeTemplate,	 nullptr, offsetof( CommandButton, m_upgradeTemplate ) },
	{ "WeaponSlot",						INI::parseLookupList,				 TheWeaponSlotTypeNamesLookupList, offsetof( CommandButton, m_weaponSlot ) },
	{ "MaxShotsToFire",				INI::parseInt,							 nullptr, offsetof( CommandButton, m_maxShotsToFire ) },
	{ "Science",							INI::parseScienceVector,					 nullptr, offsetof( CommandButton, m_science ) },
	{ "SpecialPower",					INI::parseSpecialPowerTemplate,			 nullptr, offsetof( CommandButton, m_specialPower ) },
	{ "TextLabel",						INI::parseAsciiString,			 nullptr, offsetof( CommandButton, m_textLabel ) },
	{ "DescriptLabel",				INI::parseAsciiString,			 nullptr, offsetof( CommandButton, m_descriptionLabel ) },
	{ "PurchasedLabel",				INI::parseAsciiString,			 nullptr, offsetof( CommandButton, m_purchasedLabel ) },
	{ "ConflictingLabel",			INI::parseAsciiString,			 nullptr, offsetof( CommandButton, m_conflictingLabel ) },
	{ "ButtonImage",					INI::parseAsciiString,			 nullptr, offsetof( CommandButton, m_buttonImageName ) },
	{ "CursorName",						INI::parseAsciiString,			 nullptr, offsetof( CommandButton, m_cursorName ) },
	{ "InvalidCursorName",		INI::parseAsciiString,       nullptr, offsetof( CommandButton, m_invalidCursorName ) },
	{ "ButtonBorderType",			INI::parseLookupList,				 CommandButtonMappedBorderTypeNames, offsetof( CommandButton, m_commandButtonBorder ) },
	{ "RadiusCursorType",			INI::parseIndexList,				 TheRadiusCursorNames, offsetof( CommandButton, m_radiusCursor ) },
	{ "UnitSpecificSound",		INI::parseAudioEventRTS,		 nullptr, offsetof( CommandButton, m_unitSpecificSound ) },

	{ nullptr,						nullptr,												 nullptr, 0 }

};
static void commandButtonTooltip(GameWindow *window,
											WinInstanceData *instData,
											UnsignedInt mouse)
{
	TheControlBar->showBuildTooltipLayout(window);
}

static void globalCommunicatorButtonTooltip(GameWindow *window,
	WinInstanceData *instData,
	UnsignedInt mouse)
{
	if (GameSpyGetCommunicatorConnectionStatus() == GSCOMMUNICATOR_NO_INTERNET)
	{
		TheControlBar->hideBuildTooltipLayout();
		TheMouse->setCursorTooltip(TheGameText->fetch("TOOLTIP:CommunicatorNoInternet"));
		return;
	}

	commandButtonTooltip(window, instData, mouse);
}

static void selectedUnitCameoTooltip(GameWindow* window,
	WinInstanceData* instData,
	UnsignedInt mouse)
{
	Drawable* draw = TheControlBar->getCurrentSelectedDrawable();
	Object* obj = draw ? draw->getObject() : nullptr;

	if (!obj)
	{
		ObjectID portraitObjectID = TheControlBar->getRightHUDPortraitObjectID();
		if (portraitObjectID != INVALID_ID)
			obj = TheGameLogic->findObjectByID(portraitObjectID);
	}

	if (!obj)
		return;

	TheControlBar->showSelectedUnitTooltipLayout(window, obj);
}

static void unitUpgradeTooltip(GameWindow* window,
	WinInstanceData* instData,
	UnsignedInt mouse)
{
	const UpgradeTemplate* upgrade = TheControlBar->getUpgradeTemplateForCameoWindow(window);
	if (!upgrade)
		return;

	TheControlBar->showUpgradeCameoTooltip(window, upgrade);
}

static WindowLayout* s_moneyPopupLayout = nullptr;

static Int s_moneyPopupTransferPercentage = 20; // Reborn: Default transfer percentage for money requests.

static Int getMoneyPopupFontSize()
{
	Int width = TheDisplay ? TheDisplay->getWidth() : 800;

	Real scale = width / 1920.0f;

	Int fontSize = (Int)(13.0f * scale);

	if (fontSize < 8)
		fontSize = 8;

	return fontSize;
}

static void setMoneyPopupFont(GameWindow* window)
{
	if (!window || !TheFontLibrary)
		return;

	Int fontSize = getMoneyPopupFontSize();
	GameFont* font = TheFontLibrary->getFont(AsciiString("Arial"), fontSize, 0);

	if (font)
		window->winSetFont(font);
}


static const Int MONEY_POPUP_INCOMING_REQUEST_ROW = MAX_SLOTS - 1;
static Int s_moneyPopupPlayerIndexByRow[MAX_SLOTS];

// Reborn: Shared money request cooldown state used by UI and logic message handling.
UnsignedInt s_moneyRequestCooldownEndFrameByPlayer[MAX_PLAYER_COUNT];

// Reborn: Reset all money request cooldowns for a fresh game state.
void clearMoneyRequestCooldowns()
{
	for (Int i = 0; i < MAX_PLAYER_COUNT; ++i)
	{
		s_moneyRequestCooldownEndFrameByPlayer[i] = 0;
	}
}

// Reborn: Shared pending money request state used by UI and logic message handling.
Int s_pendingMoneyRequestRequesterIndex = PLAYER_INDEX_INVALID;
Int s_pendingMoneyRequestTargetIndex = PLAYER_INDEX_INVALID;

static Bool hasPendingMoneyRequest()
{
	return s_pendingMoneyRequestRequesterIndex != PLAYER_INDEX_INVALID &&
		s_pendingMoneyRequestTargetIndex != PLAYER_INDEX_INVALID;
}

// Reborn: Clear pending money request state shared by UI and replay-safe logic messages.
void clearPendingMoneyRequest()
{
	s_pendingMoneyRequestRequesterIndex = PLAYER_INDEX_INVALID;
	s_pendingMoneyRequestTargetIndex = PLAYER_INDEX_INVALID;
}

static void populateMoneyPopupAllies();

// Reborn: Calculate the transferable money amount. No transfer is allowed if player has less than 10000 se dont need to have a minimum reserve here.
UnsignedInt getMoneyRequestTransferAmount(Player* targetPlayer)
{
	if (!targetPlayer)
		return 0;

	UnsignedInt targetMoney = targetPlayer->getMoney()->countMoney();

	return targetMoney / 5;
}

static Bool isMoneyRequestCooldownActive(Player* player, UnsignedInt* secondsRemaining = nullptr)
{
	if (!TheGameLogic || !player)
		return FALSE;

	PlayerIndex playerIndex = player->getPlayerIndex();
	if (playerIndex < 0 || playerIndex >= MAX_PLAYER_COUNT)
		return FALSE;

	UnsignedInt currentFrame = TheGameLogic->getFrame();
	UnsignedInt cooldownEndFrame = s_moneyRequestCooldownEndFrameByPlayer[playerIndex];

	if (currentFrame >= cooldownEndFrame)
	{
		if (secondsRemaining)
			*secondsRemaining = 0;

		return FALSE;
	}

	UnsignedInt framesRemaining = cooldownEndFrame - currentFrame;

	if (secondsRemaining)
		*secondsRemaining = (framesRemaining + LOGICFRAMES_PER_SECOND - 1) / LOGICFRAMES_PER_SECOND;

	return TRUE;
}

static void updateMoneyPopupTransferText(Int transferPercentage)
{
	if (!s_moneyPopupLayout || !ThePlayerList || !TheGameText)
		return;

	if (transferPercentage < 20)
		transferPercentage = 20;
	else if (transferPercentage > 80)
		transferPercentage = 80;

	GameWindow* root = s_moneyPopupLayout->getFirstWindow();
	if (!root)
		return;

	GameWindow* requestTextWin = TheWindowManager->winGetWindowFromId(root, NAMEKEY("MoneyPopup.wnd:StaticTextPlayer7"));
	GameWindow* percentTextWin = TheWindowManager->winGetWindowFromId(root, NAMEKEY("MoneyPopup.wnd:StaticTextTransferPercentage"));

	if (percentTextWin)
	{
		UnicodeString text;
		text.format(L"%d%%", transferPercentage);
		GadgetStaticTextSetText(percentTextWin, text);
	}

	Player* localPlayer = ThePlayerList->getLocalPlayer();
	if (!localPlayer || s_pendingMoneyRequestTargetIndex != localPlayer->getPlayerIndex())
		return;

	Player* requester = ThePlayerList->getNthPlayer(s_pendingMoneyRequestRequesterIndex);
	Player* target = ThePlayerList->getNthPlayer(s_pendingMoneyRequestTargetIndex);
	if (!requester || !target || !requestTextWin)
		return;

	UnsignedInt amount = (target->getMoney()->countMoney() * transferPercentage) / 100;

	UnicodeString requesterSideName;

	for (Int slotNum = 0; slotNum < MAX_SLOTS; ++slotNum)
	{
		const GameSlot* slot = TheGameInfo->getConstSlot(slotNum);
		if (!slot || !slot->isOccupied())
			continue;

		AsciiString playerName;
		playerName.format("player%d", slotNum);

		Player* slotPlayer = ThePlayerList->findPlayerWithNameKey(NAMEKEY(playerName));
		if (slotPlayer == requester)
		{
			requesterSideName = slot->getApparentPlayerTemplateDisplayName();
			break;
		}
	}

	UnicodeString requestText;
	requestText.format(
		TheGameText->fetch("GUI:MoneyRequestIncoming"),
		requester->getPlayerDisplayName().str(),
		requesterSideName.str(),
		amount);

	GadgetStaticTextSetText(requestTextWin, requestText);
}

static WindowMsgHandledType moneyRequestButtonSystem(
	GameWindow* window,
	UnsignedInt msg,
	WindowMsgData mData1,
	WindowMsgData mData2)
{
	GameWindow* control = (GameWindow*)mData1;
	if (!control || !ThePlayerList)
		return MSG_HANDLED;

	if (msg == GSM_SLIDER_TRACK && control->winGetWindowId() == NAMEKEY("MoneyPopup.wnd:SliderTransferPercentage"))
	{
		s_moneyPopupTransferPercentage = (Int)mData2;

		if (s_moneyPopupTransferPercentage < 20)
			s_moneyPopupTransferPercentage = 20;
		else if (s_moneyPopupTransferPercentage > 80)
			s_moneyPopupTransferPercentage = 80;

		return MSG_HANDLED;
	}

	if (msg != GBM_SELECTED)
		return MSG_IGNORED;

	const UnsignedInt minimumMoneyReserve = 10000;

	//GameWindow* control = (GameWindow*)mData1;
	//if (!control || !ThePlayerList)
	//	return MSG_HANDLED;

	Int rowNum = -1;

	for (Int i = 0; i < MAX_SLOTS; ++i)
	{
		AsciiString buttonName;
		buttonName.format("MoneyPopup.wnd:ButtonPlayer%d", i);

		if (control->winGetWindowId() == NAMEKEY(buttonName))
		{
			rowNum = i;
			break;
		}
	}

	if (rowNum < 0 && control->winGetWindowId() == NAMEKEY("MoneyPopup.wnd:ButtonReject"))
		rowNum = MONEY_POPUP_INCOMING_REQUEST_ROW;

	if (rowNum < 0 || rowNum >= MAX_SLOTS)
		return MSG_HANDLED;

	if (rowNum == MONEY_POPUP_INCOMING_REQUEST_ROW)
	{
		if (control->winGetWindowId() == NAMEKEY("MoneyPopup.wnd:ButtonReject"))
		{
			Player* requester = ThePlayerList->getNthPlayer(s_pendingMoneyRequestRequesterIndex);
			Player* target = ThePlayerList->getLocalPlayer();

			if (!requester || !target)
				return MSG_HANDLED;

			if (s_pendingMoneyRequestTargetIndex != target->getPlayerIndex())
				return MSG_HANDLED;

			// Reborn: Reject the pending money request through GameMessage so replay and multiplayer clients clear the same request.
			DEBUG_LOG(("RebornMoney UI append frame=%d msg=%d requester=%d target=%d",
				TheGameLogic ? TheGameLogic->getFrame() : -1,
				GameMessage::MSG_REBORN_REJECT_MONEY_REQUEST,
				requester->getPlayerIndex(),
				target->getPlayerIndex()));
			GameMessage* rejectMessage = TheMessageStream->appendMessage(GameMessage::MSG_REBORN_REJECT_MONEY_REQUEST);
			rejectMessage->appendIntegerArgument(requester->getPlayerIndex());
			rejectMessage->appendIntegerArgument(target->getPlayerIndex());

			return MSG_HANDLED;
		}
	}

	if (rowNum == MONEY_POPUP_INCOMING_REQUEST_ROW)
	{
		Player* requester = ThePlayerList->getNthPlayer(s_pendingMoneyRequestRequesterIndex);
		Player* target = ThePlayerList->getLocalPlayer();

		if (!requester || !target)
			return MSG_HANDLED;

		if (s_pendingMoneyRequestTargetIndex != target->getPlayerIndex())
			return MSG_HANDLED;

		// Reborn: Accept the pending money request through GameMessage so the transfer is replay-safe.
		DEBUG_LOG(("RebornMoney UI append frame=%d msg=%d requester=%d target=%d",
			TheGameLogic ? TheGameLogic->getFrame() : -1,
			GameMessage::MSG_REBORN_ACCEPT_MONEY_REQUEST,
			requester->getPlayerIndex(),
			target->getPlayerIndex()));
		Int transferPercentage = s_moneyPopupTransferPercentage;

		if (s_moneyPopupLayout)
		{
			GameWindow* root = s_moneyPopupLayout->getFirstWindow();
			GameWindow* sliderWin = root ? TheWindowManager->winGetWindowFromId(root, NAMEKEY("MoneyPopup.wnd:SliderTransferPercentage")) : nullptr;

			if (sliderWin)
				transferPercentage = GadgetSliderGetPosition(sliderWin);
		}

		if (transferPercentage < 20)
			transferPercentage = 20;
		else if (transferPercentage > 80)
			transferPercentage = 80;

		GameMessage* acceptMessage = TheMessageStream->appendMessage(GameMessage::MSG_REBORN_ACCEPT_MONEY_REQUEST);
		acceptMessage->appendIntegerArgument(requester->getPlayerIndex());
		acceptMessage->appendIntegerArgument(target->getPlayerIndex());
		acceptMessage->appendIntegerArgument(transferPercentage);

		return MSG_HANDLED;
	}

	Int targetPlayerIndex = s_moneyPopupPlayerIndexByRow[rowNum];
	if (targetPlayerIndex == PLAYER_INDEX_INVALID)
		return MSG_HANDLED;

	Player* targetPlayer = ThePlayerList->getNthPlayer(targetPlayerIndex);
	Player* localPlayer = ThePlayerList->getLocalPlayer();

	if (!targetPlayer || !localPlayer)
		return MSG_HANDLED;

	if (!targetPlayer->isSkirmishAIPlayer())
	{
		if (hasPendingMoneyRequest())
		{
			if (s_pendingMoneyRequestRequesterIndex == localPlayer->getPlayerIndex() &&
				s_pendingMoneyRequestTargetIndex == targetPlayer->getPlayerIndex())
			{
				// Reborn: Cancel the pending money request through GameMessage so replay and multiplayer clients clear the same request.
				DEBUG_LOG(("RebornMoney UI append frame=%d msg=%d requester=%d target=%d",
					TheGameLogic ? TheGameLogic->getFrame() : -1,
					GameMessage::MSG_REBORN_CANCEL_MONEY_REQUEST,
					localPlayer->getPlayerIndex(),
					targetPlayer->getPlayerIndex()));
				GameMessage* cancelMessage = TheMessageStream->appendMessage(GameMessage::MSG_REBORN_CANCEL_MONEY_REQUEST);
				cancelMessage->appendIntegerArgument(localPlayer->getPlayerIndex());
				cancelMessage->appendIntegerArgument(targetPlayer->getPlayerIndex());
			}

			return MSG_HANDLED;
		}

		// Reborn: Send the money request through GameMessage so pending request state is replay-safe.
		DEBUG_LOG(("RebornMoney UI append frame=%d msg=%d requester=%d target=%d",
			TheGameLogic ? TheGameLogic->getFrame() : -1,
			GameMessage::MSG_REBORN_REQUEST_MONEY,
			localPlayer->getPlayerIndex(),
			targetPlayer->getPlayerIndex()));
		GameMessage* requestMessage = TheMessageStream->appendMessage(GameMessage::MSG_REBORN_REQUEST_MONEY);
		requestMessage->appendIntegerArgument(localPlayer->getPlayerIndex());
		requestMessage->appendIntegerArgument(targetPlayer->getPlayerIndex());

		return MSG_HANDLED;
	}

	if (TheVictoryConditions &&
		TheVictoryConditions->hasSinglePlayerBeenDefeated(targetPlayer))
	{
		return MSG_HANDLED;
	}

	if (isMoneyRequestCooldownActive(localPlayer) || isMoneyRequestCooldownActive(targetPlayer))
		return MSG_HANDLED;


	UnsignedInt targetMoney = targetPlayer->getMoney()->countMoney();
	UnsignedInt availableMoney = targetMoney > minimumMoneyReserve ? targetMoney - minimumMoneyReserve : 0;
	UnsignedInt transferAmount = availableMoney / 5;

	if (transferAmount == 0)
		return MSG_HANDLED;

	// Reborn: Request money from an allied AI through GameMessage so the transfer is replay-safe.
	DEBUG_LOG(("RebornMoney UI append frame=%d msg=%d requester=%d target=%d",
		TheGameLogic ? TheGameLogic->getFrame() : -1,
		GameMessage::MSG_REBORN_REQUEST_MONEY,
		localPlayer->getPlayerIndex(),
		targetPlayer->getPlayerIndex()));
	GameMessage* requestMessage = TheMessageStream->appendMessage(GameMessage::MSG_REBORN_REQUEST_MONEY);
	requestMessage->appendIntegerArgument(localPlayer->getPlayerIndex());
	requestMessage->appendIntegerArgument(targetPlayer->getPlayerIndex());

	//UnicodeString sentMessage;
	//sentMessage.format(
	//	TheGameText->fetch("GUI:MoneySentToPlayer"),
	//	localPlayer->getPlayerDisplayName().str(),
	//	transferAmount);

	//if (targetPlayer->isLocalPlayer())
	//	TheInGameUI->message(sentMessage);


	populateMoneyPopupAllies();

	return MSG_HANDLED;
}

static void populateMoneyPopupAllies()
{
	for (Int i = 0; i < MAX_SLOTS; ++i)
		s_moneyPopupPlayerIndexByRow[i] = PLAYER_INDEX_INVALID;

	if (!s_moneyPopupLayout || !TheGameInfo || !ThePlayerList)
		return;

	GameWindow* root = s_moneyPopupLayout->getFirstWindow();
	if (!root)
		return;

	Player* localPlayer = ThePlayerList->getLocalPlayer();
	if (!localPlayer)
		return;

	Int rowNum = 0;

	for (Int slotNum = 0; slotNum < MAX_SLOTS; ++slotNum)
	{
		const GameSlot* slot = TheGameInfo->getConstSlot(slotNum);
		if (!slot || !slot->isOccupied())
			continue;

		AsciiString playerName;
		playerName.format("player%d", slotNum);

		Player* player = ThePlayerList->findPlayerWithNameKey(NAMEKEY(playerName));
		if (!player || player == localPlayer || player->isPlayerObserver())
			continue;

		if (localPlayer->getRelationship(player->getDefaultTeam()) != ALLIES)
			continue;

		AsciiString windowName;
		windowName.format("MoneyPopup.wnd:StaticTextPlayer%d", rowNum);

		GameWindow* textWin = TheWindowManager->winGetWindowFromId(root, NAMEKEY(windowName));
		if (textWin)
		{
			Color playerColor = TheMultiplayerSettings->getColor(slot->getApparentColor())->getColor();
			Color backColor = GameMakeColor(0, 0, 0, 255);

			UnicodeString playerText;
			playerText = slot->getName();
			playerText.concat(L" - ");
			playerText.concat(slot->getApparentPlayerTemplateDisplayName());

			textWin->winHide(FALSE);
			if (TheDisplay && TheDisplay->getWidth() < 1280)
				setMoneyPopupFont(textWin);
			textWin->winSetEnabledTextColors(playerColor, backColor);
			GadgetStaticTextSetText(textWin, playerText);
		}

		AsciiString buttonName;
		buttonName.format("MoneyPopup.wnd:ButtonPlayer%d", rowNum);

		GameWindow* buttonWin = TheWindowManager->winGetWindowFromId(root, NAMEKEY(buttonName));
		if (buttonWin)
		{
			buttonWin->winHide(FALSE);

			Bool isDefeated = FALSE;

			if (TheVictoryConditions)
				isDefeated = TheVictoryConditions->hasSinglePlayerBeenDefeated(player);

			// Reborn: Automatically cancel pending money requests if either participant is defeated.
			if (isDefeated &&
				hasPendingMoneyRequest() &&
				(
					s_pendingMoneyRequestTargetIndex == player->getPlayerIndex() ||
					s_pendingMoneyRequestRequesterIndex == player->getPlayerIndex()
					))
			{
				GameMessage* msg = TheMessageStream->appendMessage(GameMessage::MSG_REBORN_CANCEL_MONEY_REQUEST);

				if (msg)
				{
					msg->appendIntegerArgument(s_pendingMoneyRequestRequesterIndex);
					msg->appendIntegerArgument(s_pendingMoneyRequestTargetIndex);
				}
			}

			const UnsignedInt minimumMoneyReserve = 10000;

			UnsignedInt playerMoney = player->getMoney()->countMoney();
			Bool isLowOnMoney = (playerMoney <= minimumMoneyReserve);

			UnsignedInt localCooldownSeconds = 0;
			UnsignedInt targetCooldownSeconds = 0;

			Bool isLocalCooldownActive = isMoneyRequestCooldownActive(localPlayer, &localCooldownSeconds);
			Bool isTargetCooldownActive = isMoneyRequestCooldownActive(player, &targetCooldownSeconds);

			Bool isPendingRequestByLocalPlayer =
				hasPendingMoneyRequest() &&
				s_pendingMoneyRequestRequesterIndex == localPlayer->getPlayerIndex();

			Bool isPendingRequestTarget =
				isPendingRequestByLocalPlayer &&
				s_pendingMoneyRequestTargetIndex == player->getPlayerIndex();

			Bool isPendingRequestToLocalPlayer =
				hasPendingMoneyRequest() &&
				s_pendingMoneyRequestTargetIndex == localPlayer->getPlayerIndex();

			Bool isCooldownActive = isLocalCooldownActive || isTargetCooldownActive;
			UnsignedInt cooldownSeconds = localCooldownSeconds > targetCooldownSeconds ? localCooldownSeconds : targetCooldownSeconds;
			Bool canCancelRequest = isPendingRequestTarget;

			buttonWin->winEnable(
				canCancelRequest ||
				(
					!isDefeated &&
					!isLowOnMoney &&
					!isCooldownActive &&
					!isPendingRequestToLocalPlayer &&
					!isPendingRequestByLocalPlayer
					));

			s_moneyPopupPlayerIndexByRow[rowNum] = player->getPlayerIndex();

			if (isDefeated)
			{
				GadgetButtonSetText(buttonWin, TheGameText->fetch("GUI:Defeated"));
			}
			else if (isPendingRequestTarget)
			{
				GadgetButtonSetText(buttonWin, TheGameText->fetch("GUI:CancelRequest"));
			}
			else if (isCooldownActive)
			{
				UnicodeString cooldownText;
				cooldownText.format(TheGameText->fetch("GUI:MoneyRequestCooldown"), cooldownSeconds);
				GadgetButtonSetText(buttonWin, cooldownText);
			}
			else if (isLowOnMoney)
			{
				GadgetButtonSetText(buttonWin, TheGameText->fetch("GUI:LowOnMoney"));
			}
			else
			{
				GadgetButtonSetText(buttonWin, TheGameText->fetch("GUI:RequestMoney"));
			}

		}

		++rowNum;

		if (rowNum >= MONEY_POPUP_INCOMING_REQUEST_ROW)
			break;
	}

	while (rowNum < MONEY_POPUP_INCOMING_REQUEST_ROW)
	{
		AsciiString windowName;
		windowName.format("MoneyPopup.wnd:StaticTextPlayer%d", rowNum);

		GameWindow* textWin = TheWindowManager->winGetWindowFromId(root, NAMEKEY(windowName));
		if (textWin)
			textWin->winHide(TRUE);

		AsciiString buttonName;
		buttonName.format("MoneyPopup.wnd:ButtonPlayer%d", rowNum);

		GameWindow* buttonWin = TheWindowManager->winGetWindowFromId(root, NAMEKEY(buttonName));
		if (buttonWin)
			buttonWin->winHide(TRUE);

		++rowNum;
	}

	GameWindow* requestTextWin = TheWindowManager->winGetWindowFromId(
		root,
		NAMEKEY("MoneyPopup.wnd:StaticTextPlayer7"));

	GameWindow* requestButtonWin = TheWindowManager->winGetWindowFromId(
		root,
		NAMEKEY("MoneyPopup.wnd:ButtonPlayer7"));

	GameWindow* requestRejectButtonWin = TheWindowManager->winGetWindowFromId(
		root,
		NAMEKEY("MoneyPopup.wnd:ButtonReject"));

	GameWindow* sliderWin = TheWindowManager->winGetWindowFromId(
		root,
		NAMEKEY("MoneyPopup.wnd:SliderTransferPercentage"));

	GameWindow* percentTextWin = TheWindowManager->winGetWindowFromId(
		root,
		NAMEKEY("MoneyPopup.wnd:StaticTextTransferPercentage"));

	if (requestTextWin && requestButtonWin && requestRejectButtonWin)
	{
		Player* localPlayer = ThePlayerList->getLocalPlayer();

		if (localPlayer &&
			s_pendingMoneyRequestTargetIndex == localPlayer->getPlayerIndex() &&
			s_pendingMoneyRequestRequesterIndex != PLAYER_INDEX_INVALID)
		{
			Player* requester = ThePlayerList->getNthPlayer(s_pendingMoneyRequestRequesterIndex);
			Player* target = ThePlayerList->getNthPlayer(s_pendingMoneyRequestTargetIndex);

			if (requester && target)
			{
				Int transferPercentage = s_moneyPopupTransferPercentage;

				if (transferPercentage < 20)
					transferPercentage = 20;
				else if (transferPercentage > 80)
					transferPercentage = 80;

				if (sliderWin)
				{
					Int currentSliderPos = GadgetSliderGetPosition(sliderWin);

					if (currentSliderPos < 20 || currentSliderPos > 80)
						GadgetSliderSetPosition(sliderWin, transferPercentage);
				}

				UnsignedInt amount = (target->getMoney()->countMoney() * transferPercentage) / 100;

				UnicodeString requesterSideName;

				for (Int slotNum = 0; slotNum < MAX_SLOTS; ++slotNum)
				{
					const GameSlot* slot = TheGameInfo->getConstSlot(slotNum);
					if (!slot || !slot->isOccupied())
						continue;

					AsciiString playerName;
					playerName.format("player%d", slotNum);

					Player* slotPlayer = ThePlayerList->findPlayerWithNameKey(NAMEKEY(playerName));
					if (slotPlayer == requester)
					{
						requesterSideName = slot->getApparentPlayerTemplateDisplayName();
						break;
					}
				}

				UnicodeString requestText;
				requestText.format(
					TheGameText->fetch("GUI:MoneyRequestIncoming"),
					requester->getPlayerDisplayName().str(),
					requesterSideName.str(),
					amount);

				Color requesterColor = requester->getPlayerColor();
				Color backColor = GameMakeColor(0, 0, 0, 255);

				requestTextWin->winHide(FALSE);
				requestTextWin->winSetEnabledTextColors(requesterColor, backColor);
				GadgetStaticTextSetText(requestTextWin, requestText);

				requestButtonWin->winHide(FALSE);
				requestButtonWin->winEnable(amount > 0);
				requestRejectButtonWin->winHide(FALSE);
				requestRejectButtonWin->winEnable(TRUE);
				GadgetButtonSetText(requestButtonWin, TheGameText->fetch("GUI:Send"));

				if (sliderWin)
					sliderWin->winEnable(amount > 0);

				if (percentTextWin)
					percentTextWin->winEnable(amount > 0);
				if (percentTextWin)
				{
					UnicodeString percentText;
					percentText.format(L"%d%%", transferPercentage);
					GadgetStaticTextSetText(percentTextWin, percentText);
				}
			}
		}
		else
		{
			requestTextWin->winHide(FALSE);
			requestTextWin->winSetEnabledTextColors(
				GameMakeColor(160, 160, 160, 255),
				GameMakeColor(0, 0, 0, 255));
			GadgetStaticTextSetText(requestTextWin, UnicodeString(L"----"));

			requestButtonWin->winHide(FALSE);
			requestButtonWin->winEnable(FALSE);
			GadgetButtonSetText(requestButtonWin, TheGameText->fetch("GUI:Send"));

			requestRejectButtonWin->winHide(FALSE);
			requestRejectButtonWin->winEnable(FALSE);
			GadgetButtonSetText(requestRejectButtonWin, TheGameText->fetch("GUI:Deny"));

			GameWindow* sliderWin = TheWindowManager->winGetWindowFromId(
				root,
				NAMEKEY("MoneyPopup.wnd:SliderTransferPercentage"));

			GameWindow* percentTextWin = TheWindowManager->winGetWindowFromId(
				root,
				NAMEKEY("MoneyPopup.wnd:StaticTextTransferPercentage"));

			if (sliderWin)
				sliderWin->winEnable(FALSE);

			if (percentTextWin)
				percentTextWin->winEnable(FALSE);

			if (sliderWin)
				GadgetSliderSetPosition(sliderWin, s_moneyPopupTransferPercentage);

			if (percentTextWin)
			{
				UnicodeString percentText;
				percentText.format(L"%d%%", s_moneyPopupTransferPercentage);
				GadgetStaticTextSetText(percentTextWin, percentText);
			}
		}
	}

}

static void closeMoneyPopup()
{
	if (s_moneyPopupLayout)
	{
		GameWindow* root = s_moneyPopupLayout->getFirstWindow();
		GameWindow* sliderWin = root ? TheWindowManager->winGetWindowFromId(
			root,
			NAMEKEY("MoneyPopup.wnd:SliderTransferPercentage")) : nullptr;

		if (sliderWin)
		{
			s_moneyPopupTransferPercentage = GadgetSliderGetPosition(sliderWin);

			if (s_moneyPopupTransferPercentage < 20)
				s_moneyPopupTransferPercentage = 20;
			else if (s_moneyPopupTransferPercentage > 80)
				s_moneyPopupTransferPercentage = 80;
		}

		s_moneyPopupLayout->destroyWindows();
		deleteInstance(s_moneyPopupLayout);
		s_moneyPopupLayout = nullptr;
	}
}

static Bool canUseMoneyPopup()
{
	if (!ThePlayerList || !TheVictoryConditions)
		return FALSE;

	if (TheGameLogic->isInSinglePlayerGame())
		return FALSE;

	Player* localPlayer = ThePlayerList->getLocalPlayer();
	if (!localPlayer)
		return FALSE;

	if (localPlayer->isPlayerObserver())
		return FALSE;

	if (TheVictoryConditions->hasSinglePlayerBeenDefeated(localPlayer))
		return FALSE;

	return TRUE;
}

static Bool isMoneyPopupBlockedByModalUI()
{
	if (TheInGameUI && TheInGameUI->isQuitMenuVisible())
		return TRUE;

	GameWindow* scienceWindow = TheWindowManager->winGetWindowFromId(
		nullptr,
		TheNameKeyGenerator->nameToKey("GeneralsExpPoints.wnd:GenExpParent"));

	if (scienceWindow && !scienceWindow->winIsHidden())
		return TRUE;

	return FALSE;
}

static WindowMsgHandledType moneyDisplayInput(
	GameWindow* window,
	UnsignedInt msg,
	WindowMsgData data1,
	WindowMsgData data2)
{
	if (msg == GWM_LEFT_DOWN)
		return MSG_HANDLED;

	if (msg == GWM_LEFT_UP)
	{
		if (!canUseMoneyPopup() || isMoneyPopupBlockedByModalUI())
		{
			closeMoneyPopup();
			return MSG_HANDLED;
		}

		if (s_moneyPopupLayout)
		{
			closeMoneyPopup();
		}
		else
		{
			// Reborn: Open the money-transfer popup with the currently selected layout theme.
			s_moneyPopupLayout = TheWindowManager->winCreateLayout(
				UseGeneralsLayout() ? "MoneyPopupGen.wnd" : "MoneyPopup.wnd");

			if (s_moneyPopupLayout)
			{
				GameWindow* root = s_moneyPopupLayout->getFirstWindow();
				if (root)
				{
					root->winSetSystemFunc(moneyRequestButtonSystem);
					s_moneyPopupLayout->bringForward();
					TheWindowManager->winSetFocus(root);
				}
			}

			populateMoneyPopupAllies();
		}

		return MSG_HANDLED;
	}

	return MSG_IGNORED;
}

const UpgradeTemplate* ControlBar::getUpgradeTemplateForCameoWindow(GameWindow* window) const
{
	if (!window)
		return nullptr;

	for (Int i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; ++i)
	{
		if (m_rightHUDUpgradeCameos[i] == window)
			return m_rightHUDUpgradeTooltipTemplates[i];
	}

	return nullptr;
}

/// mark the UI as dirty so the context of everything is re-evaluated
void ControlBar::markUIDirty()
{
  m_UIDirty = TRUE;

#if defined(RTS_DEBUG)
	UnsignedInt now = TheGameLogic->getFrame();
	if( now == m_lastFrameMarkedDirty )
	{
		//Do nothing.
	}
	else if( now == m_lastFrameMarkedDirty + 1 )
	{
		m_consecutiveDirtyFrames++;
	}
	else
	{
		m_consecutiveDirtyFrames = 1;
	}
	m_lastFrameMarkedDirty = now;

	if( m_consecutiveDirtyFrames > 20 )
	{
		DEBUG_CRASH( ("Serious flaw in interface system! Either new code or INI has caused the interface to be marked dirty every frame. This problem actually causes the interface to completely lockup not allowing you to click normal game buttons.") );
	}

#endif
}

// Reborn: Read-only trays can query the watched player before a local player has been initialized.
Player* ControlBar::getCurrentlyViewedPlayer() const
{
	if (m_isObserverCommandBar)
		return getObserverLookAtPlayer();

	return ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
}

Relationship ControlBar::getCurrentlyViewedPlayerRelationship(const Team* team)
{
	if (Player* player = getCurrentlyViewedPlayer())
		return player->getRelationship(team);

	return NEUTRAL;
}

void ControlBar::populatePurchaseScience( Player* player )
{
//	TheInGameUI->deselectAllDrawables();

	const CommandSet *commandSet1;
	const CommandSet *commandSet3;
	const CommandSet *commandSet8;
	Int i;
	if(TheScriptEngine->isGameEnding())
		return;
	// get command set
	if(!player ||!player->getPlayerTemplate() || player->getPlayerTemplate()->getPurchaseScienceCommandSetRank1().isEmpty() ||
			player->getPlayerTemplate()->getPurchaseScienceCommandSetRank3().isEmpty() ||
			player->getPlayerTemplate()->getPurchaseScienceCommandSetRank8().isEmpty())
		return;
	commandSet1 = findCommandSet(player->getPlayerTemplate()->getPurchaseScienceCommandSetRank1()); // TEMP WILL CHANGE TO PROPER WAY ONCE WORKING
	commandSet3 = findCommandSet(player->getPlayerTemplate()->getPurchaseScienceCommandSetRank3()); // TEMP WILL CHANGE TO PROPER WAY ONCE WORKING
	commandSet8 = findCommandSet(player->getPlayerTemplate()->getPurchaseScienceCommandSetRank8()); // TEMP WILL CHANGE TO PROPER WAY ONCE WORKING

	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_1; i++ )
		if (m_sciencePurchaseWindowsRank1[i] != nullptr)
			m_sciencePurchaseWindowsRank1[i]->winHide(TRUE);

	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_3; i++ )
		if (m_sciencePurchaseWindowsRank3[i] != nullptr)
			m_sciencePurchaseWindowsRank3[i]->winHide(TRUE);

	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_8; i++ )
		if (m_sciencePurchaseWindowsRank8[i] != nullptr)
			m_sciencePurchaseWindowsRank8[i]->winHide(TRUE);

	// if no command set match is found hide all the buttons
	if( commandSet1 == nullptr ||
			commandSet3 == nullptr ||
			commandSet8 == nullptr )
		return;

	// populate the button with commands defined
	const CommandButton *commandButton;
	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_1; i++ )
	{
		if (m_sciencePurchaseWindowsRank1[i] == nullptr)
			continue;

		// get command button
		commandButton = commandSet1->getCommandButton(i);

		// if button is not present, just hide the window
		if( commandButton == nullptr || BitIsSet( commandButton->getOptions(), SCRIPT_ONLY ) )
		{
			// hide window on interface
			m_sciencePurchaseWindowsRank1[ i ]->winHide( TRUE );
		}
		else
		{
			// make sure the window is not hidden
			m_sciencePurchaseWindowsRank1[ i ]->winHide( FALSE );

			// Disable by default
			m_sciencePurchaseWindowsRank1[ i ]->winEnable( FALSE );

			// populate the visible button with data from the command button

			setControlCommand( m_sciencePurchaseWindowsRank1[ i ], commandButton );
			if (!commandButton->getScienceVec().empty())
			{
				ScienceType	st = commandButton->getScienceVec()[ 0 ];

				if( player->isScienceDisabled( st ) )
				{
					//A script has deemed this science disabled.
					m_sciencePurchaseWindowsRank1[ i ]->winEnable( FALSE );
				}
				else if( player->isScienceHidden( st ) )
				{
					//A script has deemed this science unavailable, thus hidden
					m_sciencePurchaseWindowsRank1[ i ]->winHide( TRUE );
				}
				else
				{
					//Handle normal game logic cases!
					if(!m_isObserverCommandBar && !player->hasScience(st) && TheScienceStore->playerHasPrereqsForScience(player, st) && TheScienceStore->getSciencePurchaseCost(st) <= player->getSciencePurchasePoints())
					{
						m_sciencePurchaseWindowsRank1[ i ]->winEnable( TRUE );
					}
					if(player->hasScience(st))
					{
						m_sciencePurchaseWindowsRank1[ i ]->winSetStatus(WIN_STATUS_ALWAYS_COLOR);
					}
					else
					{
						m_sciencePurchaseWindowsRank1[ i ]->winClearStatus(WIN_STATUS_ALWAYS_COLOR);
					}
					if(!TheScienceStore->playerHasRootPrereqsForScience(player, st))
						m_sciencePurchaseWindowsRank1[ i ]->winHide(TRUE);
				}
			}
		}

	}

	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_3; i++ )
	{
		if (m_sciencePurchaseWindowsRank3[i] == nullptr)
			continue;

		// get command button
		commandButton = commandSet3->getCommandButton(i);

		// if button is not present, just hide the window
		if( commandButton == nullptr || BitIsSet( commandButton->getOptions(), SCRIPT_ONLY ) )
		{
			// hide window on interface
			m_sciencePurchaseWindowsRank3[ i ]->winHide( TRUE );
		}
		else
		{
			// make sure the window is not hidden
			m_sciencePurchaseWindowsRank3[ i ]->winHide( FALSE );

			// Disable by default
			m_sciencePurchaseWindowsRank3[ i ]->winEnable( FALSE );

			// populate the visible button with data from the command button

			setControlCommand( m_sciencePurchaseWindowsRank3[ i ], commandButton );
			ScienceType	st = SCIENCE_INVALID;
			const ScienceVec &sv = commandButton->getScienceVec();
			if (! sv.empty())
			{
				st = sv[ 0 ];
			}

			if( player->isScienceDisabled( st ) )
			{
				//A script has deemed this science disabled.
				m_sciencePurchaseWindowsRank3[ i ]->winEnable( FALSE );
			}
			else if( player->isScienceHidden( st ) )
			{
				//A script has deemed this science unavailable, thus hidden
				m_sciencePurchaseWindowsRank3[ i ]->winHide( TRUE );
			}
			else
			{
				//Handle normal game logic cases!
				if(!m_isObserverCommandBar && !player->hasScience(st) && TheScienceStore->playerHasPrereqsForScience(player, st) && TheScienceStore->getSciencePurchaseCost(st) <= player->getSciencePurchasePoints())
				{
					m_sciencePurchaseWindowsRank3[ i ]->winEnable( TRUE );
				}
				if(player->hasScience(st))
				{
					m_sciencePurchaseWindowsRank3[ i ]->winSetStatus(WIN_STATUS_ALWAYS_COLOR);
				}
				else
				{
					m_sciencePurchaseWindowsRank3[ i ]->winClearStatus(WIN_STATUS_ALWAYS_COLOR);
				}
				if(!TheScienceStore->playerHasRootPrereqsForScience(player, st))
					m_sciencePurchaseWindowsRank3[ i ]->winHide(TRUE);
			}

		}

	}

	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_8; i++ )
	{
		if (m_sciencePurchaseWindowsRank8[i] == nullptr)
			continue;

		// get command button
		commandButton = commandSet8->getCommandButton(i);

		// if button is not present, just hide the window
		if( commandButton == nullptr || BitIsSet( commandButton->getOptions(), SCRIPT_ONLY ) )
		{
			// hide window on interface
			m_sciencePurchaseWindowsRank8[ i ]->winHide( TRUE );
		}
		else
		{
			// make sure the window is not hidden
			m_sciencePurchaseWindowsRank8[ i ]->winHide( FALSE );

			// Disable by default
			m_sciencePurchaseWindowsRank8[ i ]->winEnable( FALSE );

			// populate the visible button with data from the command button

			setControlCommand( m_sciencePurchaseWindowsRank8[ i ], commandButton );
			ScienceType	st = SCIENCE_INVALID;
			st = commandButton->getScienceVec()[ 0 ];
			if( player->isScienceDisabled( st ) )
			{
				//A script has deemed this science disabled.
				m_sciencePurchaseWindowsRank8[ i ]->winEnable( FALSE );
			}
			else if( player->isScienceHidden( st ) )
			{
				//A script has deemed this science unavailable, thus hidden
				m_sciencePurchaseWindowsRank8[ i ]->winHide( TRUE );
			}
			else
			{
				//Handle normal game logic cases!
				if(!m_isObserverCommandBar && !player->hasScience(st) && TheScienceStore->playerHasPrereqsForScience(player, st) && TheScienceStore->getSciencePurchaseCost(st) <= player->getSciencePurchasePoints())
				{
					m_sciencePurchaseWindowsRank8[ i ]->winEnable( TRUE );
				}
				if(player->hasScience(st))
				{
					m_sciencePurchaseWindowsRank8[ i ]->winSetStatus(WIN_STATUS_ALWAYS_COLOR);
				}
				else
				{
					m_sciencePurchaseWindowsRank8[ i ]->winClearStatus(WIN_STATUS_ALWAYS_COLOR);
				}
				if(!TheScienceStore->playerHasRootPrereqsForScience(player, st))
					m_sciencePurchaseWindowsRank8[ i ]->winHide(TRUE);
			}

		}

	}


	GameWindow *win = nullptr;
	UnicodeString tempUS;
	win = TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], TheNameKeyGenerator->nameToKey( "GeneralsExpPoints.wnd:StaticTextRankPointsAvailable" ) );
	if(win)
	{
		tempUS.format(L"%d", player->getSciencePurchasePoints());
		GadgetStaticTextSetText(win, tempUS);
	}

#if RTS_GENERALS
	win = TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], TheNameKeyGenerator->nameToKey( "GeneralsExpPoints.wnd:StaticTextLevel" ) );
	if(win)
	{
		tempUS.format(TheGameText->fetch("SCIENCE:Rank"), player->getRankLevel());
		GadgetStaticTextSetText(win, tempUS);
	}
#else
	// redundant to StaticTextTitle in the Zero Hour context
#endif

	win = TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], TheNameKeyGenerator->nameToKey( "GeneralsExpPoints.wnd:ProgressBarExperience" ) );
	if(win)
	{
		// Reborn: ControlBarPro omits the science experience bar; restore it for the original control bar.
		win->winHide(UseCustomControlBar());
		// Reborn: Observer panels can inspect a player at the maximum rank.
		const Int interval = player->getSkillPointsLevelUp() - player->getSkillPointsLevelDown();
		const Int progress = interval > 0 ?
			((player->getSkillPoints() - player->getSkillPointsLevelDown()) * 100) / interval : 0;
		GadgetProgressBarSetProgress(win, progress);
	}

	win = TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], TheNameKeyGenerator->nameToKey( "GeneralsExpPoints.wnd:StaticTextTitle" ) );
	if(win)
	{
		AsciiString tempAs;

		tempAs.format("SCIENCE:Rank%d", player->getRankLevel());
		GadgetStaticTextSetText(win, TheGameText->fetch(tempAs));
	}


	//
	// to avoid a one frame delay where windows may become enabled/disabled, run the update
	// at once to get it all in the correct state immediately
	//
	updateContextPurchaseScience();
/*
	// get the side select buttons
	GameWindow* win = m_contextParent[ CP_PURCHASE_SCIENCE ];

	Color color = GameMakeColor(255, 255, 255, 255);

	/// @todo srj -- evil hack testing code. do not imitate.
	ScienceVec purchasable, potential;
	TheScienceStore->getPurchasableSciences(player, purchasable, potential);
	GadgetListBoxReset(win);
	for (ScienceVec::const_iterator it = purchasable.begin(); it != purchasable.end(); ++it)
	{
		ScienceType st = *it;
		UnicodeString u;
		u.translate(TheScienceStore->getInternalNameForScience(st));
		GadgetListBoxAddEntryText(win, u, color, -1, -1);
	}
	for (ScienceVec::const_iterator it2 = potential.begin(); it2 != potential.end(); ++it2)
	{
		ScienceType st = *it2;
		AsciiString foo = "(Not Yet)";
		foo.concat(TheScienceStore->getInternalNameForScience(st));
		UnicodeString u;
		u.translate(foo);
		GadgetListBoxAddEntryText(win, u, color, -1, -1);
	}
	GadgetListBoxAddEntryText(win, L"Cancel", color, -1, -1);*/

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void ControlBar::updateContextPurchaseScience()
{
	GameWindow *win =nullptr;
	// Reborn: Show the observed player's rank and points without changing the local player.
	Player *player = m_isObserverCommandBar ? getObserverLookAtPlayer() : ThePlayerList->getLocalPlayer();
	if (!player)
		return;
	win = TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], TheNameKeyGenerator->nameToKey( "GeneralsExpPoints.wnd:ProgressBarExperience" ) );
	if(win)
	{
		// Reborn: ControlBarPro omits the science experience bar; restore it for the original control bar.
		win->winHide(UseCustomControlBar());
		// Reborn: Observer panels can inspect a player at the maximum rank.
		const Int interval = player->getSkillPointsLevelUp() - player->getSkillPointsLevelDown();
		const Int progress = interval > 0 ?
			((player->getSkillPoints() - player->getSkillPointsLevelDown()) * 100) / interval : 0;
		GadgetProgressBarSetProgress(win, progress);
	}

//	win = TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], TheNameKeyGenerator->nameToKey( "ControlBar.wnd:TextEntryGeneralName" ) );
//	if(win)
//	{
//		UnicodeString temp = GadgetTextEntryGetText(win);
//		if(temp.compare(player->getGeneralName()) != 0)
//			player->setGeneralName(temp);
//	}
/*
	/// @todo srj -- evil hack testing code. do not imitate.
	Object *obj = m_currentSelectedDrawable->getObject();

	if( obj == nullptr )
		return;

	// sanity
	if( obj->isKindOf( KINDOF_COMMANDCENTER ) == FALSE )
		switchToContext( CB_CONTEXT_NONE, nullptr );

	GameWindow* win = m_contextParent[ CP_PURCHASE_SCIENCE ];

	Int selected;
	GadgetListBoxGetSelected( win, &selected );
	if( selected != -1 )
	{
		UnicodeString usci = GadgetListBoxGetText( win, selected, 0 );
		AsciiString sci;
		sci.translate(usci);
		ScienceType st = usci.getCharAt(0) == '(' ? SCIENCE_INVALID : TheScienceStore->getScienceFromInternalName(sci);

		if (st != SCIENCE_INVALID)
		{
			GameMessage *msg = TheMessageStream->appendMessage( GameMessage::MSG_PURCHASE_SCIENCE );
			msg->appendIntegerArgument( st );
		}

		switchToContext( CB_CONTEXT_NONE, nullptr );
	}
*/

}

//-------------------------------------------------------------------------------------------------
/** parse command definition */
//-------------------------------------------------------------------------------------------------
void CommandButton::parseCommand( INI* ini, void *instance, void *store, const void *userData )
{
	const char *token = ini->getNextToken();
	Int i;

	for( i = 0; TheGuiCommandNames[ i ]; i++ )
	{

		if( stricmp( TheGuiCommandNames[ i ], token ) == 0 )
		{

			GUICommandType *command = (GUICommandType *)store;
			*command = (GUICommandType)i;
			return;

		}

	}

	REBORN_LOG(
		"INI_INVALID_DATA: Unknown GUI command token '%s'. INIFile='%s', INILine=%d.",
		token ? token : "NULL",
		ini->getFilename().str(),
		ini->getLineNum());


	// if we're here the command was not found
	throw INI_INVALID_DATA;

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
CommandButton::CommandButton()
{

	m_command = GUI_COMMAND_NONE;
	m_thingTemplate = nullptr;
	m_upgradeTemplate = nullptr;
	m_weaponSlot = PRIMARY_WEAPON;
	m_maxShotsToFire = 0x7fffffff;	// huge number
	m_science.clear();
	m_specialPower = nullptr;
	m_buttonImage = nullptr;

	//Code renderer handles these states now.
	//m_disabledImage = nullptr;
	//m_hiliteImage = nullptr;
	//m_pushedImage = nullptr;

	m_flashCount = 0;
	m_conflictingLabel.clear();
	m_cursorName.clear();
	m_descriptionLabel.clear();
	m_invalidCursorName.clear();
	m_name.clear();
	m_options = 0;
	m_multiSelectEvacuate = FALSE; // Reborn: Existing buttons remain outside unified evacuation unless explicitly opted in.
	m_purchasedLabel.clear();
	m_textLabel.clear();
	m_window = nullptr;
	m_commandButtonBorder = COMMAND_BUTTON_BORDER_NONE;
	//m_prev = nullptr;
	m_next = nullptr;
	m_radiusCursor = RADIUSCURSOR_NONE;

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
CommandButton::~CommandButton()
{

}

//-------------------------------------------------------------------------------------------------
Bool CommandButton::isValidRelationshipTarget(Relationship r) const
{
	UnsignedInt mask = 0;
	if (r == ENEMIES) mask |= NEED_TARGET_ENEMY_OBJECT;
	else if (r == ALLIES) mask |= NEED_TARGET_ALLY_OBJECT;
	else if (r == NEUTRAL) mask |= NEED_TARGET_NEUTRAL_OBJECT;

	return (m_options & mask) != 0;
}

//-------------------------------------------------------------------------------------------------
Bool CommandButton::isValidObjectTarget(const Player* sourcePlayer, const Object* targetObj) const
{
	if (!sourcePlayer || !targetObj)
		return false;

	Relationship r = sourcePlayer->getRelationship(targetObj->getTeam());

	return isValidRelationshipTarget(r);
}

//-------------------------------------------------------------------------------------------------
Bool CommandButton::isValidObjectTarget(const Object* sourceObj, const Object* targetObj) const
{
	if (!sourceObj || !targetObj)
		return false;

	Relationship r = sourceObj->getRelationship(targetObj);

	return isValidRelationshipTarget(r);
}

//-------------------------------------------------------------------------------------------------
Bool CommandButton::isValidToUseOn(const Object *sourceObj, const Object *targetObj, const Coord3D *targetLocation, CommandSourceType commandSource) const
{
	if (m_upgradeTemplate) {
		// @todo: Make a const version of pui. We're not altering the production queue, so this const-cast
		// is okay.
		ProductionUpdateInterface *pui = const_cast<Object*>(sourceObj)->getProductionUpdateInterface();
		if (pui) {
			const ProductionEntry *pe = pui->firstProduction();
			while (pe) {
				if (pe->getProductionUpgrade() != nullptr)
					return false;
				pe = pui->nextProduction(pe);
			}
			return sourceObj->affectedByUpgrade(m_upgradeTemplate) && !sourceObj->hasUpgrade(m_upgradeTemplate);
		}
		// No ProductionUpdateInterface means we can't do this.
		return false;
	}

	if( BitIsSet( m_options, COMMAND_OPTION_NEED_OBJECT_TARGET ) && !targetObj )
	{
		return false;
	}

	Coord3D pos;
	if( targetLocation )
	{
		pos.set( *targetLocation );
	}

	if( BitIsSet( m_options, NEED_TARGET_POS ) && !targetLocation )
	{
		if( targetObj )
		{
			pos.set( *targetObj->getPosition() );
		}
		else
		{
			return false;
		}
	}

	if( BitIsSet( m_options, COMMAND_OPTION_NEED_OBJECT_TARGET ) )
	{
		return TheActionManager->canDoSpecialPowerAtObject( sourceObj, targetObj, commandSource, m_specialPower, m_options, false );
	}

	if( BitIsSet( m_options, NEED_TARGET_POS ) )
	{
		return TheActionManager->canDoSpecialPowerAtLocation( sourceObj, &pos, commandSource, m_specialPower, nullptr, m_options, false );
	}

	return TheActionManager->canDoSpecialPower( sourceObj, m_specialPower, commandSource, m_options, false );
}

//-------------------------------------------------------------------------------------------------
Bool CommandButton::isReady(const Object *sourceObj) const
{
	SpecialPowerModuleInterface *mod = sourceObj->getSpecialPowerModule( m_specialPower );
	if( mod && mod->getPercentReady() == 1.0f )
		return true;

	if (m_upgradeTemplate && sourceObj->affectedByUpgrade(m_upgradeTemplate) && !sourceObj->hasUpgrade(m_upgradeTemplate))
		return true;

	return false;
}

//-------------------------------------------------------------------------------------------------
Bool CommandButton::isValidObjectTarget(const Drawable* source, const Drawable* target) const
{
	return isValidObjectTarget(source ? source->getObject() : nullptr, target ? target->getObject() : nullptr);
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// CommandSet /////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------------------------
/** These are the fields you can define in a command set, they correspond to physical
	* buttons in the GUI */
//-------------------------------------------------------------------------------------------------
const FieldParse CommandSet::m_commandSetFieldParseTable[] =
{

	{ "1",			CommandSet::parseCommandButton, (void *)nullptr,		offsetof( CommandSet, m_command ) },
	{ "2",			CommandSet::parseCommandButton, (void *)1,		offsetof( CommandSet, m_command ) },
	{ "3",			CommandSet::parseCommandButton, (void *)2,		offsetof( CommandSet, m_command ) },
	{ "4",			CommandSet::parseCommandButton, (void *)3,		offsetof( CommandSet, m_command ) },
	{ "5",			CommandSet::parseCommandButton, (void *)4,		offsetof( CommandSet, m_command ) },
	{ "6",			CommandSet::parseCommandButton, (void *)5,		offsetof( CommandSet, m_command ) },
	{ "7",			CommandSet::parseCommandButton, (void *)6,		offsetof( CommandSet, m_command ) },
	{ "8",			CommandSet::parseCommandButton, (void *)7,		offsetof( CommandSet, m_command ) },
	{ "9",			CommandSet::parseCommandButton, (void *)8,		offsetof( CommandSet, m_command ) },
	{ "10",			CommandSet::parseCommandButton, (void *)9,		offsetof( CommandSet, m_command ) },
	{ "11",			CommandSet::parseCommandButton, (void *)10,		offsetof( CommandSet, m_command ) },
	{ "12",			CommandSet::parseCommandButton, (void *)11,		offsetof( CommandSet, m_command ) },
	{ "13",			CommandSet::parseCommandButton, (void *)12,		offsetof( CommandSet, m_command ) },
	{ "14",			CommandSet::parseCommandButton, (void *)13,		offsetof( CommandSet, m_command ) },
	{ "15",			CommandSet::parseCommandButton, (void *)14,		offsetof( CommandSet, m_command ) },
	{ "16",			CommandSet::parseCommandButton, (void *)15,		offsetof( CommandSet, m_command ) },
	{ "17",			CommandSet::parseCommandButton, (void *)16,		offsetof( CommandSet, m_command ) },
	{ "18",			CommandSet::parseCommandButton, (void *)17,		offsetof( CommandSet, m_command ) },
	{ "19",			CommandSet::parseCommandButton, (void *)18,		offsetof( CommandSet, m_command ) },
	{ "20",			CommandSet::parseCommandButton, (void *)19,		offsetof( CommandSet, m_command ) },
	{ "21",			CommandSet::parseCommandButton, (void *)20,		offsetof( CommandSet, m_command ) },
	{ "22",			CommandSet::parseCommandButton, (void *)21,		offsetof( CommandSet, m_command ) },
	{ "23",			CommandSet::parseCommandButton, (void *)22,		offsetof( CommandSet, m_command ) },
	{ "24",			CommandSet::parseCommandButton, (void *)23,		offsetof( CommandSet, m_command ) },
	{ "25",			CommandSet::parseCommandButton, (void *)24,		offsetof( CommandSet, m_command ) },
	{ "26",			CommandSet::parseCommandButton, (void *)25,		offsetof( CommandSet, m_command ) },
	{ "27",			CommandSet::parseCommandButton, (void *)26,		offsetof( CommandSet, m_command ) },
	{ nullptr,			nullptr,														 nullptr,				0	}

};

//-------------------------------------------------------------------------------------------------
Bool CommandButton::isContextCommand() const
{
	return BitIsSet( m_options, CONTEXTMODE_COMMAND );
}

//-------------------------------------------------------------------------------------------------
// bleah. shouldn't be const, but is. sue me. (srj)
void CommandButton::copyImagesFrom( const CommandButton *button, Bool markUIDirtyIfChanged ) const
{
	if( m_buttonImage != button->getButtonImage() )
	{

		DEBUG_LOG(("REBORN copyImagesFrom BEFORE: this=%s src=%s thisImg=%p srcImg=%p\n",
			getName().str(),
			button->getName().str(),
			m_buttonImage,
			button->getButtonImage()));

		m_buttonImage = button->getButtonImage();

		DEBUG_LOG(("REBORN copyImagesFrom AFTER: this=%s newThisImg=%p\n",
			getName().str(),
			m_buttonImage));

		//Code renderer handles these states now.
		//m_disabledImage = button->getDisabledImage();
		//m_hiliteImage = button->getHiliteImage();
		//m_pushedImage = button->getPushedImage();

		if( markUIDirtyIfChanged )
		{
			TheControlBar->markUIDirty();
		}
	}
}

//-------------------------------------------------------------------------------------------------
// bleah. shouldn't be const, but is. sue me. (Kris) -snork!
void CommandButton::copyButtonTextFrom( const CommandButton *button, Bool shortcutButton, Bool markUIDirtyIfChanged ) const
{
	//This function was added to change the strings when you upgrade from a DaisyCutter to a MOAB. All other special
	//powers are the same.
	Bool change = FALSE;
	if( shortcutButton )
	{
		//Not the best code, but conflicting label means shortcut label (most won't have any string specified).
		if( button->getConflictingLabel().isNotEmpty() && m_textLabel.compare( button->getConflictingLabel() ) )
		{
			m_textLabel = button->getConflictingLabel();
			change = TRUE;
		}
	}
	else
	{
		//Copy the text from the purchase science button if it exists (most won't).
		if( button->getTextLabel().isNotEmpty() && m_textLabel.compare( button->getTextLabel() ) )
		{
			m_textLabel = button->getTextLabel();
			change = TRUE;
		}
	}
	if( button->getDescriptionLabel().isNotEmpty() && m_descriptionLabel.compare( button->getDescriptionLabel() ) )
	{
		m_descriptionLabel = button->getDescriptionLabel();
		change = TRUE;
	}
	if( markUIDirtyIfChanged && change )
	{
		TheControlBar->markUIDirty();
	}
}

//-------------------------------------------------------------------------------------------------
/** Parse a single command button definition */
//-------------------------------------------------------------------------------------------------
void CommandSet::parseCommandButton( INI* ini, void *instance, void *store, const void *userData )
{
	const char *token = ini->getNextToken();

	// Reborn: Explicit None clears an inherited slot; all other names retain normal command validation.
	if (token && stricmp(token, "None") == 0)
	{
		const Int buttonIndex = (Int)(intptr_t)userData;
		DEBUG_ASSERTCRASH(buttonIndex >= 0 && buttonIndex < MAX_COMMANDS_PER_SET,
			("parseCommandButton: button index '%d' out of range", buttonIndex));
		if (buttonIndex < 0 || buttonIndex >= MAX_COMMANDS_PER_SET)
			throw INI_INVALID_DATA;
		((const CommandButton **)store)[buttonIndex] = nullptr;
		return;
	}

	// get find the command button from this name
	const CommandButton *commandButton = TheControlBar->findCommandButton( AsciiString( token ) );
	if( commandButton == nullptr )
	{

		DEBUG_CRASH(( "[LINE: %d - FILE: '%s'] Unknown command '%s' found in command set",
								  ini->getLineNum(), ini->getFilename().str(), token ));

		REBORN_LOG(
			"INI_INVALID_DATA: Unknown CommandButton '%s' referenced by a CommandSet. Slot=%d, INIFile='%s', INILine=%d.",
			token ? token : "NULL",
			static_cast<int>((Int)userData) + 1,
			ini->getFilename().str(),
			ini->getLineNum());

		throw INI_INVALID_DATA;

	}

	// get the index to store the command at, and the command array itself
	const CommandButton **buttonArray = (const CommandButton **)store;
	Int buttonIndex = (Int)(intptr_t)userData;

	// sanity
	DEBUG_ASSERTCRASH( buttonIndex < MAX_COMMANDS_PER_SET, ("parseCommandButton: button index '%d' out of range",
										 buttonIndex) );

	// Reborn: Duplicate check
	for (Int i = 0; i < MAX_COMMANDS_PER_SET; ++i)
	{
		if (i != buttonIndex && buttonArray[i] != nullptr)
		{
			if (buttonArray[i] == commandButton)
			{
				if (commandButton->getCommandType() != GUI_COMMAND_EXIT_CONTAINER)
				{
					DEBUG_CRASH(("[LINE: %d - FILE: '%s'] Duplicate command '%s' found in command set at slots %d and %d",
						ini->getLineNum(), ini->getFilename().str(), token, i + 1, buttonIndex + 1));
				}
				break;
			}
		}
	}

	// save it
	buttonArray[ buttonIndex ] = commandButton;

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
CommandSet::CommandSet(const AsciiString& name) :
	m_name(name),
	m_next(nullptr)
{
	for( Int i = 0; i < MAX_COMMANDS_PER_SET; i++ )
		m_command[ i ] = nullptr;
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
const CommandButton* CommandSet::getCommandButton(Int i) const
{
	const CommandButton* button;
  // Check for TheGameLogic == null, cause it is in Worldbuilder, and wb gets command bar info. jba.
	if (TheGameLogic && TheGameLogic->findControlBarOverride(m_name, i, button))
		return button;

	return m_command[i];
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void CommandSet::friend_addToList(CommandSet** listHead)
{
	m_next = *listHead;
	*listHead = this;
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
CommandSet::~CommandSet()
{

}

///////////////////////////////////////////////////////////////////////////////////////////////////
// ControlBar /////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
ControlBar::ControlBar()
{
	Int i;
	m_commandButtons = nullptr;
	m_commandSets = nullptr;
	m_controlBarSchemeManager = nullptr;
	m_isObserverCommandBar = FALSE;
	m_observerLookAtPlayer = nullptr;
	m_observedPlayer = nullptr;
	m_buildToolTipLayout = nullptr;
	m_showBuildToolTipLayout = FALSE;

	m_animateDownWin1Pos.x = m_animateDownWin1Pos.y = 0;
	m_animateDownWin1Size.x = m_animateDownWin1Size.y = 0;
	m_animateDownWin2Pos.x = m_animateDownWin2Pos.y = 0;
	m_animateDownWin2Size.x = m_animateDownWin2Size.y = 0;

	m_animateDownWindow = nullptr;
	m_animTime = 0;

	m_rightHUDPortraitObjectID = INVALID_ID;

	for( i = 0; i < MAX_COMMANDS_PER_SET; i++)
	{
		m_commonCommands[i] = nullptr;
	}

	m_currContext = CB_CONTEXT_NONE;
	m_defaultControlBarPosition.x = m_defaultControlBarPosition.y = 0;
	m_genStarFlash = FALSE;
	m_genStarFlashTimeAccumulator = 0.0f;
	m_genStarOff = nullptr;
	m_genStarOn  = nullptr;
	m_UIDirty    = FALSE;
	//	m_controlBarResizer = nullptr;
	m_buildUpClockColor = GameMakeColor(0,0,0,100);
	m_commandBarBorderColor = GameMakeColor(0,0,0,100);
	for( i = 0; i < NUM_CONTEXT_PARENTS; i++ )
		m_contextParent[ i ] = nullptr;
	for( i = 0; i < MAX_COMMANDS_PER_SET; i++ )
	{
		m_commandWindows[ i ] = nullptr;
	// removed from multiplayer branch
		//m_commandMarkers[ i ] = nullptr;
	}

	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_1; i++ )
		m_sciencePurchaseWindowsRank1[i] = nullptr;
	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_3; i++ )
		m_sciencePurchaseWindowsRank3[i] = nullptr;
	for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_8; i++ )
		m_sciencePurchaseWindowsRank8[i] = nullptr;

	for( i = 0; i < MAX_SPECIAL_POWER_SHORTCUTS; i++ )
	{
		m_specialPowerShortcutButtons[i] = nullptr;
		m_specialPowerShortcutButtonParents[i] = nullptr;
		m_shortcutButtonAnimations[i] = nullptr; // Reborn: Allocate per-slot animation managers only when a new shortcut enters.
	}

	m_specialPowerShortcutParent = nullptr;
	m_specialPowerLayout = nullptr;
	m_scienceLayout = nullptr;
	m_rightHUDWindow = nullptr;
	m_rightHUDCameoWindow = nullptr;
	for( i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; i++ )
		m_rightHUDUpgradeCameos[i];
	for (i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; ++i)
	{
		m_rightHUDUpgradeTooltipTemplates[i] = nullptr;
	}
	m_rightHUDUnitSelectParent = nullptr;
	m_communicatorButton = nullptr;
	m_globalCommunicatorButton = nullptr;
	m_globalCommunicatorButtonParent = nullptr;
	m_globalCommunicatorButtonEnabled = TRUE;
	// Reborn: Missing preferences default to no shortcut badges.
	m_showShortcutsOnButtons = FALSE;
	for (Int badge = 0; badge < MAX_COMMAND_SHORTCUT_BADGES; ++badge)
		m_commandShortcutStrings[badge] = nullptr;
	m_globalCommunicatorConnectionStatus = -1;
	m_globalCommunicatorAnimationFrame = -1;
	m_globalCommunicatorAnimationTime = 0;
	m_currentSelectedDrawable = nullptr;
	m_currContext = CB_CONTEXT_NONE;
	m_rallyPointDrawableID = INVALID_DRAWABLE_ID;
	m_displayedConstructPercent = -1.0f;
	m_displayedOCLTimerSeconds = 0;
	m_displayedQueueCount = 0;
	resetBuildQueueData();
	resetContainData();
	m_lastRecordedInventoryCount = 0;

	m_videoManager = nullptr;
	m_animateWindowManager = nullptr;
	m_generalsScreenAnimate = nullptr;
	m_animateWindowManagerForGenShortcuts = nullptr;
	m_globalCommunicatorAnimateWindowManager = nullptr;
	m_commandFlashTimeAccumulator = 0.0f;
	m_toggleButtonUpIn = nullptr;
	m_toggleButtonUpOn = nullptr;
	m_toggleButtonUpPushed = nullptr;
	m_toggleButtonDownIn = nullptr;
	m_toggleButtonDownOn = nullptr;
	m_toggleButtonDownPushed = nullptr;

	m_generalButtonEnable = nullptr;
	m_generalButtonHighlight = nullptr;
	m_genArrow = nullptr;
	m_sideSelectAnimateDown = FALSE;
	updateCommandBarBorderColors(GAME_COLOR_UNDEFINED,GAME_COLOR_UNDEFINED,GAME_COLOR_UNDEFINED,GAME_COLOR_UNDEFINED);

	m_radarAttackGlowOn = FALSE;
	m_remainingRadarAttackGlowFrames = 0;
	m_radarAttackGlowWindow = nullptr;

#if defined(RTS_DEBUG)
	m_lastFrameMarkedDirty = 0;
	m_consecutiveDirtyFrames = 0;
#endif

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
ControlBar::~ControlBar()
{
	// Reborn: Animation managers reference live windows; release them before any shortcut layout is destroyed.
	for (Int i = 0; i < MAX_SPECIAL_POWER_SHORTCUTS; ++i)
	{
		delete m_shortcutButtonAnimations[i];
		m_shortcutButtonAnimations[i] = nullptr;
	}

	// Reborn: Release cached badge strings before the display string manager shuts down.
	for (Int badge = 0; badge < MAX_COMMAND_SHORTCUT_BADGES; ++badge)
	{
		if (m_commandShortcutStrings[badge])
			TheDisplayStringManager->freeDisplayString(m_commandShortcutStrings[badge]);
		m_commandShortcutStrings[badge] = nullptr;
	}
	if (s_moneyPopupLayout)
	{
		s_moneyPopupLayout->destroyWindows();
		deleteInstance(s_moneyPopupLayout);
		s_moneyPopupLayout = nullptr;
	}

	if(m_scienceLayout)
	{
		m_scienceLayout->destroyWindows();
		deleteInstance(m_scienceLayout);
		m_scienceLayout = nullptr;
	}
	m_genArrow = nullptr;

	delete m_videoManager;
	m_videoManager = nullptr;

	delete m_animateWindowManagerForGenShortcuts;
	m_animateWindowManagerForGenShortcuts = nullptr;

	delete m_globalCommunicatorAnimateWindowManager;
	m_globalCommunicatorAnimateWindowManager = nullptr;

	delete m_animateWindowManager;
	m_animateWindowManager = nullptr;

	delete m_generalsScreenAnimate;
	m_generalsScreenAnimate = nullptr;

	delete m_controlBarSchemeManager;
	m_controlBarSchemeManager = nullptr;

//	delete m_controlBarResizer;
//	m_controlBarResizer = nullptr;

	// destroy all the command set definitions
	CommandSet *set;
	while( m_commandSets )
	{
		set = m_commandSets->friend_getNext();
		deleteInstance(m_commandSets);
		m_commandSets = set;

	}

	// destroy all our command button definitions
	CommandButton *button;
	while( m_commandButtons )
	{
		button = m_commandButtons->friend_getNext();
		deleteInstance(m_commandButtons);
		m_commandButtons = button;

	}
	if(m_buildToolTipLayout)
	{
		m_buildToolTipLayout->destroyWindows();
		deleteInstance(m_buildToolTipLayout);
		m_buildToolTipLayout = nullptr;
	}

	if(m_specialPowerLayout)
	{
		m_specialPowerLayout->destroyWindows();
		deleteInstance(m_specialPowerLayout);
		m_specialPowerLayout = nullptr;
	}

	m_radarAttackGlowWindow = nullptr;

	if (m_rightHUDCameoWindow && m_rightHUDCameoWindow->winGetUserData())
	{
		delete m_rightHUDCameoWindow->winGetUserData();
		m_rightHUDCameoWindow->winSetUserData(nullptr);
	}

}
void ControlBarPopupDescriptionUpdateFunc( WindowLayout *layout, void *param );

//-------------------------------------------------------------------------------------------------
/** Initialize the control bar, this is our interface to the context sensitive GUI */
//-------------------------------------------------------------------------------------------------
void ControlBar::init()
{
	INI ini;
	// Reborn: Load shortcut visibility independently of the optional communicator window.
	UserPreferences shortcutPreferences;
	LoadRebornOmegaPreferences(shortcutPreferences);
	m_showShortcutsOnButtons = shortcutPreferences["ShowShortcutsOnButtons"] == "yes";

	m_sideSelectAnimateDown = FALSE;
	// load the command buttons
	ini.loadFileDirectory( "Data\\INI\\Default\\CommandButton", INI_LOAD_OVERWRITE, nullptr );
	ini.loadFileDirectory( "Data\\INI\\CommandButton", INI_LOAD_OVERWRITE, nullptr );

	// load the command sets
	ini.loadFileDirectory( "Data\\INI\\CommandSet", INI_LOAD_OVERWRITE, nullptr );

	// post process step after loading the command buttons and command sets
	postProcessCommands();

	// Init the scheme manager, this will call its own INI init function.
	m_controlBarSchemeManager = NEW ControlBarSchemeManager;
	m_controlBarSchemeManager->init();

	//Added this check because the builder uses the ControlBar, but doesn't care about
	//the GUI.
	if( TheWindowManager )
	{
		//
		// the control bar has several windows that make up our context sensitive interface, we
		// want those parent windows so that we can easily hide and show them to make the
		// interface context sensitive
		//
		NameKeyType id;
		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:ControlBarParent" );
		m_contextParent[ CP_MASTER ] = TheWindowManager->winGetWindowFromId( nullptr, id );
	m_contextParent[ CP_MASTER ]->winGetPosition(&m_defaultControlBarPosition.x, &m_defaultControlBarPosition.y);

		m_scienceLayout = TheWindowManager->winCreateLayout("GeneralsExpPoints.wnd");
		m_scienceLayout->hide(TRUE);
		id = TheNameKeyGenerator->nameToKey( "GeneralsExpPoints.wnd:GenExpParent" );

		m_contextParent[ CP_PURCHASE_SCIENCE ] = TheWindowManager->winGetWindowFromId( nullptr, id );//m_scienceLayout->getFirstWindow();

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:UnderConstructionWindow" );
		m_contextParent[ CP_UNDER_CONSTRUCTION ] = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:OCLTimerWindow" );
		m_contextParent[ CP_OCL_TIMER ] = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:BeaconWindow" );
		m_contextParent[ CP_BEACON ] = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:CommandWindow" );
		m_contextParent[ CP_COMMAND ] = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:ProductionQueueWindow" );
		m_contextParent[ CP_BUILD_QUEUE ] = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:ObserverPlayerListWindow" );
		m_contextParent[ CP_OBSERVER_LIST ] = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:ObserverPlayerInfoWindow" );
		m_contextParent[ CP_OBSERVER_INFO ] = TheWindowManager->winGetWindowFromId( nullptr, id );


		// get the command windows and save for easy access later
		Int i;
		ICoord2D commandSize, commandPos;
		AsciiString windowName;
		for( i = 0; i < MAX_COMMANDS_PER_SET; i++ )
		{

			windowName.format( "ControlBar.wnd:ButtonCommand%02d", i + 1 );
			id = TheNameKeyGenerator->nameToKey( windowName.str() );
			m_commandWindows[ i ] =
				TheWindowManager->winGetWindowFromId( m_contextParent[ CP_COMMAND ], id );
			if (m_commandWindows[ i ])
			{
				m_commandWindows[ i ]->winGetPosition(&commandPos.x, &commandPos.y);
				m_commandWindows[ i ]->winGetSize(&commandSize.x, &commandSize.y);
				m_commandWindows[ i ]->winSetStatus( WIN_STATUS_USE_OVERLAY_STATES );
			}

	// removed from multiplayer branch
//			windowName.format( "ControlBar.wnd:CommandMarker%02d", i + 1 );
//			id = TheNameKeyGenerator->nameToKey( windowName.str() );
//			m_commandMarkers[ i ] =
//				TheWindowManager->winGetWindowFromId( m_contextParent[ CP_COMMAND ], id );
//			// set the size and position to make sure their in the same place as the buttons.
//			m_commandMarkers[i]->winSetPosition(commandPos.x -2, commandPos.y - 2);
//			m_commandMarkers[i]->winSetSize(commandSize.x + 2, commandSize.y + 2);



		}


		for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_1; i++ )
		{
			windowName.format( "GeneralsExpPoints.wnd:ButtonRank1Number%d", i );
			id = TheNameKeyGenerator->nameToKey( windowName.str() );
			m_sciencePurchaseWindowsRank1[ i ] =
				TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], id );
			if (m_sciencePurchaseWindowsRank1[ i ] != nullptr)
				m_sciencePurchaseWindowsRank1[ i ]->winSetStatus( WIN_STATUS_USE_OVERLAY_STATES );
		}
		for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_3; i++ )
		{
			windowName.format( "GeneralsExpPoints.wnd:ButtonRank3Number%d", i );
			id = TheNameKeyGenerator->nameToKey( windowName.str() );
			m_sciencePurchaseWindowsRank3[ i ] =
				TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], id );
			if (m_sciencePurchaseWindowsRank3[ i ] != nullptr)
				m_sciencePurchaseWindowsRank3[ i ]->winSetStatus( WIN_STATUS_USE_OVERLAY_STATES );
		}

		for( i = 0; i < MAX_PURCHASE_SCIENCE_RANK_8; i++ )
		{
			windowName.format( "GeneralsExpPoints.wnd:ButtonRank8Number%d", i );
			id = TheNameKeyGenerator->nameToKey( windowName.str() );
			m_sciencePurchaseWindowsRank8[ i ] =
				TheWindowManager->winGetWindowFromId( m_contextParent[ CP_PURCHASE_SCIENCE ], id );
			if (m_sciencePurchaseWindowsRank8[ i ] != nullptr)
				m_sciencePurchaseWindowsRank8[ i ]->winSetStatus( WIN_STATUS_USE_OVERLAY_STATES );
		}

		// keep a pointer to the window making up the right HUD display
		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:RightHUD" );
		m_rightHUDWindow = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:WinUnitSelected" );
		m_rightHUDUnitSelectParent = TheWindowManager->winGetWindowFromId( nullptr, id );

		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:CameoWindow" );
		m_rightHUDCameoWindow = TheWindowManager->winGetWindowFromId( nullptr, id );
		for( i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; i++ )
		{
			windowName.format( "ControlBar.wnd:UnitUpgrade%d", i+1 );
			id = TheNameKeyGenerator->nameToKey( windowName.str() );
			m_rightHUDUpgradeCameos[ i ] =
				TheWindowManager->winGetWindowFromId( m_rightHUDWindow, id );
			m_rightHUDUpgradeCameos[ i ]->winSetStatus( WIN_STATUS_USE_OVERLAY_STATES );
		}

//		m_transitionHandler = NEW GameWindowTransitionsHandler;
//		m_transitionHandler->load();
//		m_transitionHandler->init();

		// don't forget about the communicator button CCB
		id = TheNameKeyGenerator->nameToKey( "ControlBar.wnd:PopupCommunicator" );
		m_communicatorButton = TheWindowManager->winGetWindowFromId( nullptr, id );
		setControlCommand(m_communicatorButton, findCommandButton("NonCommand_Communicator") );
		m_communicatorButton->winSetTooltipFunc(commandButtonTooltip);

		GameWindow *globalCommunicatorButton = TheWindowManager->winGetWindowFromId(
			nullptr, TheNameKeyGenerator->nameToKey("GlobalCommunicatorButton.wnd:ButtonGlobalCommunicator"));
		if (globalCommunicatorButton)
		{
			setControlCommand(globalCommunicatorButton, findCommandButton("NonCommand_Communicator"));
			globalCommunicatorButton->winSetTooltipFunc(globalCommunicatorButtonTooltip);
			m_globalCommunicatorAnimateWindowManager = NEW AnimateWindowManager;

			UserPreferences rebornPreferences;
			LoadRebornOmegaPreferences(rebornPreferences);
			m_globalCommunicatorButton = globalCommunicatorButton;
			m_globalCommunicatorButtonParent = globalCommunicatorButton->winGetParent();
			m_globalCommunicatorButtonEnabled = rebornPreferences["ShowCommunicatorButton"] != "no";
			updateGlobalCommunicatorButtonImage();
			updateGlobalCommunicatorButtonVisibility();
		}

		GameWindow *win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey("ControlBar.wnd:ButtonOptions"));
		if(win)
		{
			setControlCommand(win, findCommandButton("NonCommand_Options") );
			win->winSetTooltipFunc(commandButtonTooltip);
		}
		win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey("ControlBar.wnd:ButtonIdleWorker"));
		if(win)
		{
			setControlCommand(win, findCommandButton("NonCommand_IdleWorker") );
			win->winSetTooltipFunc(commandButtonTooltip);
		}
		win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey("ControlBar.wnd:ButtonPlaceBeacon"));
		if(win)
		{
			setControlCommand(win, findCommandButton("NonCommand_Beacon") );
			win->winSetTooltipFunc(commandButtonTooltip);
		}
		win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey("ControlBar.wnd:ButtonGeneral"));
		if(win)
		{
			setControlCommand(win, findCommandButton("NonCommand_GeneralsExperience") );
			win->winSetTooltipFunc(commandButtonTooltip);
		}
		win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey("ControlBar.wnd:ButtonLarge"));
		if(win)
		{
			setControlCommand(win, findCommandButton("NonCommand_UpDown") );
			win->winSetTooltipFunc(commandButtonTooltip);
		}

		win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey("ControlBar.wnd:PowerWindow"));
		if(win)
		{
			win->winSetTooltipFunc(commandButtonTooltip);
		}
		win = TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey("ControlBar.wnd:MoneyDisplay"));
		if (win)
		{
			win->winSetTooltipFunc(commandButtonTooltip);
			win->winSetInputFunc(moneyDisplayInput);
		}
		// Reborn: Helper window for Money Popup. Creates larger hit area for mouse input
		win = TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey("ControlBar.wnd:MoneyDisplayInput"));
		if (win)
		{
			win->winSetTooltipFunc(commandButtonTooltip);
			win->winSetInputFunc(moneyDisplayInput);
		}
		win = TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey("ControlBar.wnd:GeneralsExp"));
		if(win)
		{
			win->winSetTooltipFunc(commandButtonTooltip);
		}

		m_radarAttackGlowWindow = TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey("ControlBar.wnd:WinUAttack"));


		win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey( "ControlBar.wnd:BackgroundMarker" ));
		win->winGetScreenPosition(&m_controlBarForegroundMarkerPos.x, &m_controlBarForegroundMarkerPos.y);
		win = TheWindowManager->winGetWindowFromId(nullptr,TheNameKeyGenerator->nameToKey( "ControlBar.wnd:BackgroundMarker" ));
		win->winGetScreenPosition(&m_controlBarBackgroundMarkerPos.x,&m_controlBarBackgroundMarkerPos.y);

		if(!m_videoManager)
			m_videoManager = NEW WindowVideoManager;
		if(!m_animateWindowManager)
			m_animateWindowManager = NEW AnimateWindowManager;
		if(!m_generalsScreenAnimate)
			m_generalsScreenAnimate = NEW AnimateWindowManager;
		if(!m_animateWindowManagerForGenShortcuts)
			m_animateWindowManagerForGenShortcuts = NEW AnimateWindowManager;
		m_buildToolTipLayout = TheWindowManager->winCreateLayout( "ControlBarPopupDescription.wnd" );
		if(m_buildToolTipLayout)
		{
			m_buildToolTipLayout->hide(TRUE);
			m_buildToolTipLayout->setUpdate(ControlBarPopupDescriptionUpdateFunc);
		}

		m_genStarOn = TheMappedImageCollection ? (Image *)TheMappedImageCollection->findImageByName("BarButtonGenStarON") : nullptr;
		m_genStarOff = TheMappedImageCollection ? (Image *)TheMappedImageCollection->findImageByName("BarButtonGenStarOFF") : nullptr;
		m_genStarFlash = TRUE;
		m_lastFlashedAtPointValue = -1;

		m_rankVeteranIcon = TheMappedImageCollection ? TheMappedImageCollection->findImageByName( "SSChevron1L" ) : nullptr;
		m_rankEliteIcon		= TheMappedImageCollection ? TheMappedImageCollection->findImageByName( "SSChevron2L" ) : nullptr;
		m_rankHeroicIcon	= TheMappedImageCollection ? TheMappedImageCollection->findImageByName( "SSChevron3L" ) : nullptr;


//		if(!m_controlBarResizer)
//			m_controlBarResizer = NEW ControlBarResizer;
//		m_controlBarResizer->init();



		// Initialize the Observer controls
		initObserverControls();

		// by default switch to the none context
		switchToContext( CB_CONTEXT_NONE, nullptr );
	}

}

//-------------------------------------------------------------------------------------------------
/** Reset the context sensitive control bar GUI */
//-------------------------------------------------------------------------------------------------
void ControlBar::reset()
{
	if (s_moneyPopupLayout)
	{
		s_moneyPopupLayout->destroyWindows();
		deleteInstance(s_moneyPopupLayout);
		s_moneyPopupLayout = nullptr;
	}

	hideSpecialPowerShortcut();
	// do not destroy the rally drawable, it will get destroyed with everything else during a reset
	m_rallyPointDrawableID = INVALID_DRAWABLE_ID;
	if(m_radarAttackGlowWindow)
		m_radarAttackGlowWindow->winEnable(TRUE);
	m_radarAttackGlowOn = FALSE;
	m_remainingRadarAttackGlowFrames = 0;

	m_displayedConstructPercent = -1.0f;
	m_displayedOCLTimerSeconds = 0;

	m_isObserverCommandBar = FALSE; // reset us to use a normal command bar
	m_observerLookAtPlayer = nullptr;
	m_observedPlayer = nullptr;

	if(m_buildToolTipLayout)
		m_buildToolTipLayout->hide(TRUE);
	m_showBuildToolTipLayout = FALSE;

	if(m_animateWindowManager)
		m_animateWindowManager->reset();

	if(m_animateWindowManagerForGenShortcuts)
		m_animateWindowManagerForGenShortcuts->reset();

	if(m_generalsScreenAnimate)
		m_generalsScreenAnimate->reset();


	if(m_videoManager)
		m_videoManager->reset();

	// go back to default context
	switchToContext( CB_CONTEXT_NONE, nullptr );
	m_sideSelectAnimateDown = FALSE;
	if(m_animateDownWindow)
	{
		TheWindowManager->winDestroy( m_animateDownWindow );
		m_animateDownWindow = nullptr;
	}

	for( size_t i = 0; i < ARRAY_SIZE(m_commandWindows); ++i )
	{
		if( m_commandWindows[ i ] )
		{
			GadgetButtonSetData( m_commandWindows[ i ], nullptr );
		}
	}

	// Remove any overridden sets.
	CommandSet *set, *nextSet;
	set = m_commandSets;
	while (set) {
		Bool possibleAdjustment = FALSE;
		nextSet = set->friend_getNext();
		if (set == m_commandSets) {
			possibleAdjustment = TRUE;
		}

		Overridable *stillValid = set->deleteOverrides();
		if (stillValid == nullptr && possibleAdjustment) {
			m_commandSets = nextSet;
		}

		set = nextSet;
	}

	// Remove any overridden command buttons.
	CommandButton *button, *nextButton;
	button = m_commandButtons;
	while (button) {
		Bool possibleAdjustment = FALSE;
		nextButton = button->friend_getNext();
		if (button == m_commandButtons) {
			possibleAdjustment = TRUE;
		}

		button->setFlashCount(0);

		Overridable *stillValid = button->deleteOverrides();
		if (stillValid == nullptr && possibleAdjustment) {
			m_commandButtons = nextButton;
		}

		button = nextButton;
	}
	if(TheTransitionHandler)
		TheTransitionHandler->remove("ControlBarArrow");
	m_genArrow = nullptr;

	m_lastFlashedAtPointValue = -1;
	m_genStarFlash = TRUE;
}

//-------------------------------------------------------------------------------------------------
/** Update phase, we can track if our selected object is destroyed, update button
	* percentages, status, enabled status etc */
//-------------------------------------------------------------------------------------------------
void ControlBar::update()
{
	if (TheGlobalData->m_headless)
		return;

	updateGlobalCommunicatorButtonImage();
	updateGlobalCommunicatorButtonVisibility();
	if (m_globalCommunicatorAnimateWindowManager && m_globalCommunicatorButtonParent &&
		!m_globalCommunicatorButtonParent->winIsHidden())
	{
		m_globalCommunicatorAnimateWindowManager->update();
	}

	if (s_moneyPopupLayout)
	{
		Bool shouldClose = FALSE;

		if (!canUseMoneyPopup())
			shouldClose = TRUE;

		if (TheInGameUI && TheInGameUI->isQuitMenuVisible())
			shouldClose = TRUE;

		if (isMoneyPopupBlockedByModalUI())
			shouldClose = TRUE;

		GameWindow* scienceWindow =
			TheWindowManager->winGetWindowFromId(
				nullptr,
				TheNameKeyGenerator->nameToKey("GeneralsExpPoints.wnd:GenExpParent"));

		if (scienceWindow && !scienceWindow->winIsHidden())
			shouldClose = TRUE;

		if (shouldClose)
		{
			closeMoneyPopup();
		}
		else
		{
			populateMoneyPopupAllies();
		}
	}
	getStarImage();
	updateRadarAttackGlow();
	if(m_controlBarSchemeManager)
		m_controlBarSchemeManager->update();

	// Update our video manager
	if( m_videoManager )
		m_videoManager->update();

	if (m_animateWindowManager)
		m_animateWindowManager->update();

	if (m_animateWindowManager)
		{
			if (m_animateWindowManager->isFinished() && m_animateWindowManager->isReversed())
			{
				Int id = (Int)TheNameKeyGenerator->nameToKey("ControlBar.wnd:ControlBarParent");
				GameWindow *window = TheWindowManager->winGetWindowFromId(nullptr, id);
				if (window && !window->winIsHidden())
					window->winHide(TRUE);
			}
		}

	if(m_animateWindowManagerForGenShortcuts)
		m_animateWindowManagerForGenShortcuts->update();
	// Reborn: Newly added buttons wait offscreen during whole-bar motion instead of receiving two simultaneous slides.
	if (m_specialPowerShortcutParent && !m_specialPowerShortcutParent->winIsHidden() &&
		(!m_animateWindowManagerForGenShortcuts ||
		 (m_animateWindowManagerForGenShortcuts->isFinished() && !m_animateWindowManagerForGenShortcuts->isReversed())))
	{
		for (Int i = 0; i < MAX_SPECIAL_POWER_SHORTCUTS; ++i)
			if (m_shortcutButtonAnimations[i]) m_shortcutButtonAnimations[i]->update();
	}
	if (m_animateWindowManagerForGenShortcuts && m_specialPowerShortcutParent)
		{
			if (m_animateWindowManagerForGenShortcuts->isFinished() && m_animateWindowManagerForGenShortcuts->isReversed())
			{
				if (m_specialPowerShortcutParent && !m_specialPowerShortcutParent->winIsHidden())
					m_specialPowerShortcutParent->winHide(TRUE);
			}
		}



	if( !m_buildToolTipLayout->isHidden())
	{
		m_buildToolTipLayout->runUpdate();
		m_showBuildToolTipLayout = FALSE;
	}
/*
	else if( m_buildToolTipLayout )
	{
		hideBuildTooltipLayout();
	}*/

	GameWindow* moneyWin = TheWindowManager->winGetWindowFromId(
		nullptr,
		TheNameKeyGenerator->nameToKey("ControlBar.wnd:MoneyDisplay"));

	if (moneyWin)
	{
		Player* localPlayer = ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;

		if (hasPendingMoneyRequest() &&
			localPlayer &&
			s_pendingMoneyRequestTargetIndex == localPlayer->getPlayerIndex())
		{
			UnsignedInt blinkFrame = TheGameLogic ? TheGameLogic->getFrame() : 0;

			if ((blinkFrame / 15) % 2)
			{
				moneyWin->winSetEnabledTextColors(
					GameMakeColor(255, 255, 0, 255),
					GameMakeColor(0, 0, 0, 255));
			}
			else
			{
				moneyWin->winSetEnabledTextColors(
					GameMakeColor(255, 255, 255, 255),
					GameMakeColor(0, 0, 0, 255));
			}
		}
		else
		{
			moneyWin->winSetEnabledTextColors(
				GameMakeColor(255, 255, 255, 255),
				GameMakeColor(0, 0, 0, 255));
		}
	}

	updateSpecialPowerShortcut();
	// if we're an observer, don't do the complete update
	if( m_isObserverCommandBar)
	{
		if((TheGameLogic->getFrame() % (LOGICFRAMES_PER_SECOND/2)) == 0)
		{
			populateObserverInfoWindow();
			// Reborn: Follow newly acquired or lost powers even though observers skip normal dirty-UI population.
			populateSpecialPowerShortcut(getCurrentlyViewedPlayer());
			// Reborn: Refresh acquired powers and unspent points while observing live games and replays.
			if (!m_contextParent[CP_PURCHASE_SCIENCE]->winIsHidden())
				showPurchaseScience();
		}

		Drawable *drawToEvaluateFor = nullptr;
		if( TheInGameUI->getSelectCount() > 1 )
		{
			// Attempt to isolate a Drawable here to evaluate
			// The need arises when selected is an AngryMob,
			// whose selection actually consists of varied units
			// but is represented in the UI as a single unit,
			// so we must isolate and evaluate only the Nexus
			drawToEvaluateFor = TheGameClient->findDrawableByID( TheInGameUI->getSoloNexusSelectedDrawableID() ) ;
		}
		else // get the first and only drawble in the selection list
			// TheSuperHackers @fix Mauller 07/04/2025 The first access to this can return an empty list
			if (!TheInGameUI->getAllSelectedDrawables()->empty()) {
				drawToEvaluateFor = TheInGameUI->getAllSelectedDrawables()->front();
			}

		Object* obj = drawToEvaluateFor ? drawToEvaluateFor->getObject() : nullptr;
		m_currentSelectedDrawable = drawToEvaluateFor;
		setPortraitByObject(obj);

		const Coord3D* exitPosition = nullptr;
		if (obj && obj->getControllingPlayer() == getCurrentlyViewedPlayer() && obj->getObjectExitInterface())
			exitPosition = obj->getObjectExitInterface()->getRallyPoint();

		showRallyPoint(exitPosition);
		return;
	}


	// TheSuperHackers @tweak bobtista 12/11/2026 Flash on a wall-clock cycle so the rate is independent of render frame rate and logic time scale.
	const Real flashIntervalSeconds = 10.0f / (Real)BaseFps;
	m_commandFlashTimeAccumulator += TheFramePacer->getUpdateTime();
	const Bool flashStep = m_commandFlashTimeAccumulator >= flashIntervalSeconds;
	while( m_commandFlashTimeAccumulator >= flashIntervalSeconds )
	{
		m_commandFlashTimeAccumulator -= flashIntervalSeconds;
	}

	if( flashStep )
	{
		// go through all the command buttons to see which one needs to flash
		for( size_t i = 0; i < ARRAY_SIZE(m_commandWindows); ++i )
		{
			GameWindow *button = m_commandWindows[ i ];
			if( button != nullptr)
			{
				const CommandButton *commandButton = (const CommandButton *)GadgetButtonGetData(button);
				if( commandButton != nullptr )
				{
					if( commandButton->getFlashCount() > 0 )
					{
						if( commandButton->getFlashCount() % 2 == 0 )
						{
							commandButton->setFlashCount(commandButton->getFlashCount() - 1);
							button->winSetStatus( WIN_STATUS_FLASHING );
						}
						else
						{
							commandButton->setFlashCount(commandButton->getFlashCount() - 1);
							button->winClearStatus( WIN_STATUS_FLASHING );
						}
					}
				}
			}
		}
	}

	if(!m_contextParent[ CP_PURCHASE_SCIENCE ]->winIsHidden())
		updateContextPurchaseScience();

	//
	// first, if the UI is dirty repopulate the UI with what the user should see for all the
	// selected drawables
	//
	if( m_UIDirty )
	{
		evaluateContextUI();
		populateSpecialPowerShortcut(ThePlayerList->getLocalPlayer());
		// if we have a build tooltip layout, update it with the new data.
		repopulateBuildTooltipLayout();
	}

	// enable/disable the beacon button depending on if the max has been reached
	if (ThePlayerList && ThePlayerList->getLocalPlayer() && ThePlayerList->getLocalPlayer()->getPlayerTemplate())
	{
		Int count;
		const ThingTemplate *thing = TheThingFactory->findTemplate( ThePlayerList->getLocalPlayer()->getPlayerTemplate()->getBeaconTemplate() );
		ThePlayerList->getLocalPlayer()->countObjectsByThingTemplate( 1, &thing, false, &count );
		static NameKeyType beaconPlacementButtonID = NAMEKEY("ControlBar.wnd:ButtonPlaceBeacon");
		GameWindow *win = TheWindowManager->winGetWindowFromId(nullptr, beaconPlacementButtonID);
		if (win)
		{
			if (count < TheMultiplayerSettings->getMaxBeaconsPerPlayer())
			{
				win->winEnable(TRUE);
			}
			else
			{
				win->winEnable(FALSE);
			}
		}
	}

	//
	// most control bar contexts have one selected thing that we switch on and update
	// based on if that thing changed in some way ... the exception is when multi selected
	//
	if( m_currContext == CB_CONTEXT_MULTI_SELECT )
	{

		updateContextMultiSelect();
		return;

	}

	// if nothing is selected get out of here except if we're in the Purchase science context... that requires
	// us to not have anything selected
	if( m_currentSelectedDrawable == nullptr )
	{

		// we better be in the default none context
		DEBUG_ASSERTCRASH( m_currContext == CB_CONTEXT_NONE, ("ControlBar::update no selection, but not we're not showing the default NONE context") );
		return;

	}



	// if our selected drawable has no object get out of here
	Object *obj = nullptr;
	if(m_currentSelectedDrawable)
		obj = m_currentSelectedDrawable->getObject();
	if( obj == nullptr )
	{

		switchToContext( CB_CONTEXT_NONE, nullptr );
		return;

	}

	switch( m_currContext )
	{

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_NONE:
			break;

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_COMMAND:
			updateContextCommand();
			break;

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_STRUCTURE_INVENTORY:
			updateContextStructureInventory();
			break;

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_BEACON:
			updateContextBeacon();
			break;

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_UNDER_CONSTRUCTION:
			updateContextUnderConstruction();
			break;

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_OCL_TIMER:
			updateContextOCLTimer();
			break;

	}



}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void ControlBar::onDrawableSelected( Drawable *draw )
{

	// set a dirty flag so next time we update we can reconstruct the UI
	markUIDirty();

	// cancel any pending GUI commands
	TheInGameUI->setGUICommand( nullptr );


}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void ControlBar::onDrawableDeselected( Drawable *draw )
{

	// set a dirty flag so next time we update we can reconstruct the UI
	markUIDirty();

	if (TheInGameUI->getSelectCount() == 0)
	{
		// we just deselected everything - cancel any pending GUI commands
		TheInGameUI->setGUICommand( nullptr );
	}

	//
	// always when becoming unselected should we remove any build placement icons because if
	// we have some and are in the middle of a build process, it must obviously be over now
	// because we are no longer selecting the dozer or worker
	//
	TheInGameUI->placeBuildAvailable( nullptr, nullptr );

}

//-------------------------------------------------------------------------------------------------

const Image *ControlBar::getStarImage()
{
	if(m_lastFlashedAtPointValue > ThePlayerList->getLocalPlayer()->getSciencePurchasePoints() || ThePlayerList->getLocalPlayer()->getSciencePurchasePoints() <= 0)
		m_genStarFlash = FALSE;
	else
		m_lastFlashedAtPointValue = ThePlayerList->getLocalPlayer()->getSciencePurchasePoints();

	GameWindow *win= TheWindowManager->winGetWindowFromId( nullptr, TheNameKeyGenerator->nameToKey( "ControlBar.wnd:ButtonGeneral" ) );
	if(!win)
		return nullptr;
	if(!m_genStarFlash)
	{
		GadgetButtonSetEnabledImage(win, m_generalButtonEnable);
		return nullptr;
	}

	// TheSuperHackers @tweak bobtista 27/06/2026 Blink on a wall-clock cycle so the rate is independent of render frame rate and logic time scale.
	m_genStarFlashTimeAccumulator += TheFramePacer->getUpdateTime();
	const Real blinkPeriodSeconds = 1.0f;
	while( m_genStarFlashTimeAccumulator >= blinkPeriodSeconds )
	{
		m_genStarFlashTimeAccumulator -= blinkPeriodSeconds;
	}
	if( m_genStarFlashTimeAccumulator >= blinkPeriodSeconds / 2 )
	{
		GadgetButtonSetEnabledImage(win, m_generalButtonHighlight);
		return nullptr;
	}

	GadgetButtonSetEnabledImage(win, m_generalButtonEnable);

	return nullptr;

}


//-------------------------------------------------------------------------------------------------
void ControlBar::onPlayerRankChanged(const Player *p)
{
	if (!p->isLocalPlayer())
		return;

	if(!(m_lastFlashedAtPointValue > ThePlayerList->getLocalPlayer()->getSciencePurchasePoints()))
	{
		if(TheTransitionHandler && TheInGameUI->getInputEnabled())
			TheTransitionHandler->setGroup("ControlBarArrow");
	}
//	populateSpecialPowerShortcut((Player *)p);
	m_genStarFlash = TRUE;
	/// @todo implement me
	markUIDirty();
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void ControlBar::onPlayerSciencePurchasePointsChanged(const Player *p)
{
	if (!p->isLocalPlayer())
		return;
	if(!(m_lastFlashedAtPointValue > ThePlayerList->getLocalPlayer()->getSciencePurchasePoints()))
	{
		if(TheTransitionHandler && TheInGameUI->getInputEnabled())
			TheTransitionHandler->setGroup("ControlBarArrow");
	}
//	populateSpecialPowerShortcut((Player *)p);
	m_genStarFlash = TRUE;
	/// @todo implement me
	markUIDirty();
}

//-------------------------------------------------------------------------------------------------
/** Given the drawables that we have selected into our context sensitive UI, evaluate
	* and perform all UI manipulations to make the GUI show to the user what we want them
	* to see */
//-------------------------------------------------------------------------------------------------
void ControlBar::evaluateContextUI()
{

	//
	// the UI has been "evaluated" and is now displaying the most current and correct
	// information to the player
	//
	m_UIDirty = FALSE;

	// if our purchase science window is up, we will want to update it by repopulating it.
	if(!m_contextParent[ CP_PURCHASE_SCIENCE ]->winIsHidden())
		showPurchaseScience();

	// erase any current state of the GUI by switching out to the empty context
	switchToContext( CB_CONTEXT_NONE, nullptr );

	// sanity, nothing selected
	if( TheInGameUI->getSelectCount() == 0 )
		return;

	// get the list of drawable IDs from the in game UI
	const DrawableList *selectedDrawables = TheInGameUI->getAllSelectedDrawables();

	// sanity
	if( selectedDrawables->empty() == TRUE )
		return;

	//Make sure the selected objects are in fact, controllable! If not, then
	//we don't show any GUI commands for them!!!
	//This is used when we select enemy objects or objects on another team.
	//@todo we may want to show their portrait
	if( !TheInGameUI->areSelectedObjectsControllable() )
	{
		//Also make sure the unit isn't a garrisonable neutral civ team building!
		Drawable *draw = selectedDrawables->front();

		//sanity
		if( !draw )
		{
			return;
		}
		Object *obj = draw->getObject();
		if( !obj )
		{
			return;
		}

		if (obj->getControllingPlayer() &&
			obj->getControllingPlayer()->getPlayerTemplate() &&
			obj->getControllingPlayer()->getPlayerTemplate()->getBeaconTemplate().compare(obj->getTemplate()->getName()) == 0
			)
		{
			switchToContext( CB_CONTEXT_BEACON, draw );
		}
		else
		{
			switchToContext( CB_CONTEXT_NONE, draw );
		}

		//Check for a contain interface and a enemy relationship and reject that!
		ContainModuleInterface *contain = obj->getContain();
		if( contain && contain->getContainMax() > 0 )
		{

			const Player *otherPlayer = contain->getApparentControllingPlayer(ThePlayerList->getLocalPlayer());
			if (!otherPlayer)
				otherPlayer = obj->getControllingPlayer();
			Player *player = ThePlayerList->getLocalPlayer();

			if( !player || !otherPlayer )
			{
				//Sanity.
				return;
			}
			Relationship relation = player->getRelationship( otherPlayer->getDefaultTeam() );

			//Note: All following checks already account for the fact that this object
			//isn't ours.

			//The only case we can actually see a non-controlled controlbar is a neutral garrisonable structure.
			if( !contain->isGarrisonable() || relation != NEUTRAL )
			{
				//Can't peek inside enemy/allied containers period!
				return;
			}
		}
		else
		{
			return;
		}
	}

	//
	// when we have multiple things selected, we will only display the common commands
	// in the center command bar that can be displayed with multi-units selected
	//


	Drawable *drawToEvaluateFor = nullptr;
	Bool multiSelect = FALSE;


	if( TheInGameUI->getSelectCount() > 1 )
	{
		// Attempt to isolate a Drawable here to evaluate
		// The need arises when selected is an AngryMob,
		// whose selection actually consists of varied units
		// but is represented in the UI as a single unit,
		// so we must isolate and evaluate only the Nexus
		drawToEvaluateFor = TheGameClient->findDrawableByID( TheInGameUI->getSoloNexusSelectedDrawableID() ) ;
		multiSelect = ( drawToEvaluateFor == nullptr );

	}
	else // get the first and only drawble in the selection list
		drawToEvaluateFor = selectedDrawables->front();



	if( multiSelect )
	{
		switchToContext( CB_CONTEXT_MULTI_SELECT, nullptr );
	}
	else if ( drawToEvaluateFor )// either we have exactly one drawable, or we have isolated one to evaluate for...
	{

		// get the first and only drawable in the selection list
		//Drawable *draw = selectedDrawables->front();

		// sanity
		//if( draw == nullptr )
		//	return;

		// get object
		Object *obj = drawToEvaluateFor->getObject();
		if( obj == nullptr )
			return;

		// we show no interface for objects being sold
		if( obj->getStatusBits().test( OBJECT_STATUS_SOLD ) )
			return;

		static const NameKeyType key_OCLUpdate = NAMEKEY( "OCLUpdate" );
		OCLUpdate *update = (OCLUpdate*)obj->findUpdateModule( key_OCLUpdate );

		//
		// a command center is context sensitive itself, if a side has *NOT* been chosen we display
		// the side select interface for command centers only, but note how under construction is
		// more important than anything
		//
		Bool contextSelected = FALSE;
		if( obj->getStatusBits().test( OBJECT_STATUS_UNDER_CONSTRUCTION ) )
		{

			switchToContext( CB_CONTEXT_UNDER_CONSTRUCTION, drawToEvaluateFor );
			contextSelected = TRUE;

		}

		// check for a regular switch to the appropriate context
		if( contextSelected == FALSE )
		{
			ContainModuleInterface *cmi = obj->getContain();

			if( cmi && cmi->isGarrisonable() && obj->getCommandSetString().isEmpty() )
			{
				//Kris: This is a convenient section to graft an inventory commandset for
				//garrisoned troops. However, we only want to use this if we DON'T have
				//a commandset defined. If we do, then trust that the commandset will
				//handle it!

				Player *localPlayer = ThePlayerList->getLocalPlayer();
				Relationship relationship;

				// we cannot select objects that are controlled by our enemies
				relationship = localPlayer->getRelationship( obj->getTeam() );
				if( obj->isLocallyControlled() == TRUE || relationship == NEUTRAL )
					switchToContext( CB_CONTEXT_STRUCTURE_INVENTORY, drawToEvaluateFor );

			}
			else if( update )
			{
				switchToContext( CB_CONTEXT_OCL_TIMER, drawToEvaluateFor );
			}
			else if( obj->getCommandSetString().isEmpty() == FALSE )
			{

				switchToContext( CB_CONTEXT_COMMAND, drawToEvaluateFor );

			}
			else if (obj->getControllingPlayer()->getPlayerTemplate()->getBeaconTemplate().compare(obj->getTemplate()->getName()) == 0)
			{
				switchToContext( CB_CONTEXT_BEACON, drawToEvaluateFor );
			}
			else
				switchToContext( CB_CONTEXT_NONE, drawToEvaluateFor );
		}

	}

}

//-------------------------------------------------------------------------------------------------
/** Find a command button of the given name if present */
//-------------------------------------------------------------------------------------------------
CommandButton *ControlBar::findNonConstCommandButton( const AsciiString& name )
{

	for( const CommandButton *command = m_commandButtons; command; command = command->getNext() )
		if( command->getName() == name )
			return const_cast<CommandButton*>((const CommandButton*)command->getFinalOverride());

	return nullptr;  // not found

}

//-------------------------------------------------------------------------------------------------
/** Allocate a new command button, assign name, and tie to list */
//-------------------------------------------------------------------------------------------------
CommandButton *ControlBar::newCommandButton( const AsciiString& name )
{
	CommandButton *newButton;

	// allocate new button
	newButton = newInstance(CommandButton);

	// assign name
	newButton->setName(name);

	// link to list
	newButton->friend_addToList(&m_commandButtons);

	// return the new button
	return newButton;

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
CommandButton *ControlBar::newCommandButtonOverride( CommandButton *buttonToOverride )
{
	if (!buttonToOverride) {
		return nullptr;
	}

	CommandButton *newOverride;

	// allocate new button
	newOverride = newInstance(CommandButton);

	*newOverride = *buttonToOverride;

	newOverride->markAsOverride();
	buttonToOverride->setNextOverride(newOverride);

	return newOverride;
}

//-------------------------------------------------------------------------------------------------
/** Parse a command set */
//-------------------------------------------------------------------------------------------------
/*static*/ void ControlBar::parseCommandSetDefinition( INI *ini )
{
	AsciiString name;
	CommandSet *commandSet;

	// read the name
	const char* c = ini->getNextToken();
	name.set( c );

	// find existing item if present
	commandSet = TheControlBar->findNonConstCommandSet( name );
	if( commandSet == nullptr )
	{

		// allocate a new item
		commandSet = TheControlBar->newCommandSet( name );
		if (ini->getLoadType() == INI_LOAD_CREATE_OVERRIDES) {
			commandSet->markAsOverride();
		}
	}
	else if( ini->getLoadType() != INI_LOAD_CREATE_OVERRIDES )
	{
		//Holy crap, this sucks to debug!!!
		//If you have two different command sets, the previous
		//code would simply allow you to define multiple command set
		//with the same name, and just nuke the old button with the new one.
		//So, I (KM) have added this assert to notify in case of two same-name
		//command set.
		DEBUG_CRASH(( "[LINE: %d in '%s'] Duplicate commandset %s found!", ini->getLineNum(), ini->getFilename().str(), name.str() ));

		REBORN_LOG(
			"INI_INVALID_DATA: Duplicate CommandSet definition '%s'. LoadType=%d, INIFile='%s', INILine=%d.",
			name.str(),
			static_cast<int>(ini->getLoadType()),
			ini->getFilename().str(),
			ini->getLineNum());

		throw INI_INVALID_DATA;

		//@todo SUPPORT OVERRIDES -- JM
	} else {
		commandSet = TheControlBar->newCommandSetOverride(commandSet);
	}

	// sanity
	DEBUG_ASSERTCRASH( commandSet, ("parseCommandSetDefinition: Unable to allocate set '%s'", name.str()) );

	// parse the ini definition
	ini->initFromINI( commandSet, commandSet->friend_getFieldParse() );

}

//-------------------------------------------------------------------------------------------------
/** Find existing command set by name */
//-------------------------------------------------------------------------------------------------
CommandSet* ControlBar::findNonConstCommandSet( const AsciiString& name )
{
	CommandSet* set;

	for( set = m_commandSets; set != nullptr; set = set->friend_getNext() )
		if( set->getName() == name )
			return const_cast<CommandSet*>((const CommandSet *) set);

	return nullptr;  // set not found

}
//-------------------------------------------------------------------------------------------------
/** find existing command button if present	*/
//-------------------------------------------------------------------------------------------------
const CommandButton *ControlBar::findCommandButton( const AsciiString& name )
{
	CommandButton *btn =  findNonConstCommandButton(name);
	if( btn )
	{
		btn = (CommandButton *)btn->friend_getFinalOverride();
	}
	return btn;
}

//-------------------------------------------------------------------------------------------------
/** Find existing command set by name */
//-------------------------------------------------------------------------------------------------
const CommandSet* ControlBar::findCommandSet(const AsciiString& name) const
{
	const CommandSet* set = m_commandSets;

	while (set)
	{
		if (set->getName() == name)
		{
			set = (const CommandSet*)set->friend_getFinalOverride();
			return set;
		}

		set = set->friend_getNext();
	}

	return nullptr;
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Keep superweapon structures that also serve as player-upgrade facilities buildable.
	* Reborn: The same exemption also covers structures required as object prerequisites. */
//-------------------------------------------------------------------------------------------------
Bool ControlBar::isNoSuperweaponRestrictionExempt(const ThingTemplate* thingTemplate) const
{
#if !RTS_GENERALS
	auto commandSetContainsPlayerUpgrade = [this](const AsciiString& commandSetName) -> Bool
	{
		if (commandSetName.isEmpty())
			return FALSE;

		const CommandSet* commandSet = findCommandSet(commandSetName);
		if (!commandSet)
			return FALSE;

		for (Int slot = 0; slot < MAX_COMMANDS_PER_SET; ++slot)
		{
			const CommandButton* commandButton = commandSet->getCommandButton(slot);
			if (commandButton && commandButton->getCommandType() == GUI_COMMAND_PLAYER_UPGRADE)
				return TRUE;
		}

		return FALSE;
	};

	if (!thingTemplate)
		return FALSE;

	if (thingTemplate->isPrerequisite())
		return TRUE;

	if (commandSetContainsPlayerUpgrade(thingTemplate->friend_getCommandSetString()))
		return TRUE;

	const ModuleInfo& moduleInfo = thingTemplate->getBehaviorModuleInfo();
	for (Int moduleIndex = 0; moduleIndex < moduleInfo.getCount(); ++moduleIndex)
	{
		if (moduleInfo.getNthName(moduleIndex).compareNoCase("CommandSetUpgrade") != 0)
			continue;

		const CommandSetUpgradeModuleData* moduleData =
			static_cast<const CommandSetUpgradeModuleData*>(moduleInfo.getNthData(moduleIndex));
		if (moduleData &&
			(commandSetContainsPlayerUpgrade(moduleData->m_newCommandSet) ||
				commandSetContainsPlayerUpgrade(moduleData->m_newCommandSetAlt)))
		{
			return TRUE;
		}
	}
#endif

	return FALSE;
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Disable only the superweapon functionality of an exempt upgrade facility. */
//-------------------------------------------------------------------------------------------------
Bool ControlBar::isNoSuperweaponFunctionalityDisabled(const ThingTemplate* thingTemplate) const
{
#if !RTS_GENERALS
	return TheGameLogic &&
		TheGameLogic->getSuperweaponRestriction() == SUPERWEAPON_RESTRICTION_NO_SUPERWEAPONS &&
		thingTemplate && thingTemplate->isMaxSimultaneousDeterminedBySuperweaponRestriction() &&
		isNoSuperweaponRestrictionExempt(thingTemplate);
#else
	return FALSE;
#endif
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Remove lobby-controlled superweapon construction buttons from every command set.
	* Scanning the final command-set list also covers submenu sets and every CommandSetUpgrade target.
	* The overrides are match-local and are cleared by GameLogic::reset(). */
//-------------------------------------------------------------------------------------------------
void ControlBar::applyNoSuperweaponRestriction()
{
#if !RTS_GENERALS
	if (!TheGameLogic)
		return;

	auto removeSpecialPowerButtons = [this](const AsciiString& commandSetName)
	{
		if (commandSetName.isEmpty())
			return;

		const CommandSet* commandSet = findCommandSet(commandSetName);
		if (!commandSet)
			return;

		for (Int slot = 0; slot < MAX_COMMANDS_PER_SET; ++slot)
		{
			const CommandButton* commandButton = commandSet->getCommandButton(slot);
			if (!commandButton)
				continue;

			const GUICommandType commandType = commandButton->getCommandType();
			const Bool isSpecialPowerCommand = commandType == GUI_COMMAND_SPECIAL_POWER ||
				commandType == GUI_COMMAND_SPECIAL_POWER_FROM_SHORTCUT ||
				commandType == GUI_COMMAND_SPECIAL_POWER_CONSTRUCT ||
				commandType == GUI_COMMAND_SPECIAL_POWER_CONSTRUCT_FROM_SHORTCUT;
			const SpecialPowerTemplate* specialPower = commandButton->getSpecialPowerTemplate();
			if (isSpecialPowerCommand && specialPower && specialPower->hasPublicTimer())
			{
				// Reborn: Preserve upgrade and utility buttons while removing the disabled superweapon action.
				TheGameLogic->setControlBarOverride(commandSet->getName(), slot, nullptr);
			}
		}
	};

	auto removeTemplateSpecialPowerButtons = [this, &removeSpecialPowerButtons](const ThingTemplate* thingTemplate)
	{
		removeSpecialPowerButtons(thingTemplate->friend_getCommandSetString());

		const ModuleInfo& moduleInfo = thingTemplate->getBehaviorModuleInfo();
		for (Int moduleIndex = 0; moduleIndex < moduleInfo.getCount(); ++moduleIndex)
		{
			if (moduleInfo.getNthName(moduleIndex).compareNoCase("CommandSetUpgrade") != 0)
				continue;

			const CommandSetUpgradeModuleData* moduleData =
				static_cast<const CommandSetUpgradeModuleData*>(moduleInfo.getNthData(moduleIndex));
			if (moduleData)
			{
				removeSpecialPowerButtons(moduleData->m_newCommandSet);
				removeSpecialPowerButtons(moduleData->m_newCommandSetAlt);
			}
		}
	};

	for (const CommandSet* commandSet = m_commandSets; commandSet; commandSet = commandSet->friend_getNext())
	{
		for (Int slot = 0; slot < MAX_COMMANDS_PER_SET; ++slot)
		{
			const CommandButton* commandButton = commandSet->getCommandButton(slot);
			if (!commandButton)
				continue;

			const GUICommandType commandType = commandButton->getCommandType();
			const Bool isSpecialPowerShortcut = commandType == GUI_COMMAND_SPECIAL_POWER_FROM_SHORTCUT ||
				commandType == GUI_COMMAND_SPECIAL_POWER_CONSTRUCT_FROM_SHORTCUT;
			const SpecialPowerTemplate* specialPower = commandButton->getSpecialPowerTemplate();
			if (isSpecialPowerShortcut && specialPower && specialPower->hasPublicTimer())
			{
				// Reborn: Remove disabled superweapons from the global shortcut command set as well.
				// Selecting another unit repopulates this bar, so hiding only the current window is not persistent.
				TheGameLogic->setControlBarOverride(commandSet->getName(), slot, nullptr);
				continue;
			}

			if (commandType != GUI_COMMAND_DOZER_CONSTRUCT)
				continue;

			const ThingTemplate* thingTemplate = commandButton->getThingTemplate();
			if (!thingTemplate || !thingTemplate->isMaxSimultaneousDeterminedBySuperweaponRestriction())
				continue;

			if (isNoSuperweaponRestrictionExempt(thingTemplate))
			{
				removeTemplateSpecialPowerButtons(thingTemplate);
			}
			else
			{
				TheGameLogic->setControlBarOverride(commandSet->getName(), slot, nullptr);
			}
		}
	}
#endif
}

//-------------------------------------------------------------------------------------------------
/** Allocate a new command set, link to list, initialize to default, and return it */
//-------------------------------------------------------------------------------------------------
CommandSet *ControlBar::newCommandSet( const AsciiString& name )
{
	// allocate a new set
	CommandSet* set = newInstance(CommandSet)(name);
	// add it to the list.
	set->friend_addToList(&m_commandSets);
	// return the newly created set
	return set;

}

//-------------------------------------------------------------------------------------------------
/** Create an overridden command set. */
//-------------------------------------------------------------------------------------------------
CommandSet *ControlBar::newCommandSetOverride( CommandSet *setToOverride )
{
	if (!setToOverride) {
		return nullptr;
	}

	// allocate a new set
	CommandSet* set = newInstance(CommandSet)(setToOverride->getName());

	// it's an override; DON'T add it to the main list.
	// !!! DO NOT DO THIS !!! -- > set->friend_addToList(&m_commandSets); <-- !!! DO NOT DO THIS !!!

	*set = *setToOverride;
	set->markAsOverride();

	setToOverride->setNextOverride(set);

	return set;
}

//-------------------------------------------------------------------------------------------------
/** Process a button click for the context sensitive GUI */
//-------------------------------------------------------------------------------------------------
CBCommandStatus ControlBar::processContextSensitiveButtonClick( GameWindow *button,
																																GadgetGameMessage gadgetMessage )
{

	// call command processing method
	return processCommandUI( button, gadgetMessage );

}

//-------------------------------------------------------------------------------------------------
/** Process a button click for the context sensitive GUI */
//-------------------------------------------------------------------------------------------------
CBCommandStatus ControlBar::processContextSensitiveButtonTransition( GameWindow *button,
																																GadgetGameMessage gadgetMessage )
{

	// call command processing method
	return processCommandTransitionUI( button, gadgetMessage );

}


//-------------------------------------------------------------------------------------------------
/** Switch the user interface to the new context specified and fill out any of the
	* art and/or buttons that we need to for the new context using data from the object
	* passed in */
//-------------------------------------------------------------------------------------------------
void ControlBar::switchToContext( ControlBarContext context, Drawable *draw )
{

	// restore the right hud to a plain window
	setPortraitByObject( nullptr );

	Object *obj = draw ? draw->getObject() : nullptr;
	setPortraitByObject( obj );

	// if we're switching context, we have to repopulate the hotkey manager
	if(TheHotKeyManager)
		TheHotKeyManager->reset();

	// ... and also remove any radius cursor that is active.
	TheInGameUI->setRadiusCursorNone();

	// save a pointer for the currently selected drawable
	m_currentSelectedDrawable = draw;

	if (IsInGameChatActive() == FALSE && TheGameLogic && !TheGameLogic->isInShellGame()) {
		TheWindowManager->winSetFocus( nullptr );
	}

	// hide/un-hide the appropriate windows for the context
	switch( context )
	{

		//-------------------------------------------------------------------------------------------------
		case CB_CONTEXT_NONE:
		{

			// show or hide the right window groups
			//m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( TRUE );
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( TRUE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( TRUE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( TRUE );

			//Clear any potentially flashing buttons!
			for( int i = 0; i < MAX_COMMANDS_PER_SET; i++ )
			{
				// the implementation won't necessarily use the max number of windows possible
				if (m_commandWindows[ i ])
				{
					m_commandWindows[ i ]->winClearStatus( WIN_STATUS_FLASHING );
				}
			}
			// if there is a current selected drawable then we wil display a selection portrait if present
			if( draw )
			{
				//Get the current thing template.
				const ThingTemplate *thing = draw->getTemplate();

				//Special case -- if we are a GLA hole, then get the rebuild building template
				Object *obj = draw->getObject();
				if( obj && obj->isKindOf( KINDOF_REBUILD_HOLE ) )
				{
					RebuildHoleBehaviorInterface *rhbi = RebuildHoleBehavior::getRebuildHoleBehaviorInterfaceFromObject( obj );
					if( rhbi )
					{
						thing = rhbi->getRebuildTemplate();
					}
				}

				//Set the correct portrait.
				setPortraitByObject( obj );
			}

			// do not show any rally point marker
			showRallyPoint( nullptr );

			break;

		}

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_COMMAND:
		{

			// show or hide the right window groups
			//m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( FALSE );
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( TRUE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( TRUE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( TRUE );

			// fill the specific UI info
			populateCommand( draw->getObject() );

			//
			// for objects that are able to create units, we show a build queue if we actually
			// actually have something in production, otherwise we show the selection portrait
			//
			if( obj )
			{
				ProductionUpdateInterface *pu = obj->getProductionUpdateInterface();

				if( pu && pu->firstProduction() != nullptr )
				{

					m_contextParent[ CP_BUILD_QUEUE ]->winHide( FALSE );
					populateBuildQueue( obj );
					setPortraitByObject( nullptr );
				}
				else
				{
					setPortraitByObject( obj );
				}

			}

			break;

		}

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_STRUCTURE_INVENTORY:
		{

			// show or hide the right window groups
			//m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( FALSE );
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( TRUE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( TRUE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( TRUE );

			// fill the specific UI info
			populateStructureInventory( draw->getObject() );

			break;

		}

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_BEACON:
		{

			// show or hide the right window groups
			//m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( TRUE );
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( FALSE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( TRUE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( TRUE );


			// fill the specific UI info
			populateBeacon( draw->getObject() );

			break;

		}

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_UNDER_CONSTRUCTION:
		{

			// show or hide the right window groups
			//m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( TRUE );
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( TRUE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( FALSE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( TRUE );

			// fill the specific UI info
			populateUnderConstruction( draw->getObject() );

			break;

		}

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_OCL_TIMER:
		{

			// show or hide the right window groups
//			m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( TRUE );
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( TRUE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( TRUE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( FALSE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( TRUE );

			// fill the specific UI info
			populateOCLTimer( draw->getObject() );

			break;

		}

		//---------------------------------------------------------------------------------------------
		case CB_CONTEXT_MULTI_SELECT:
		{

			// show or hide the right window groups
//			m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( FALSE );		// multi select shows common commands
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( TRUE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( TRUE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( TRUE );


			// fill the specific UI info
			populateMultiSelect();

			break;

		}
		case CB_CONTEXT_OBSERVER_LIST:
		{

			// show or hide the right window groups
//			m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
			m_contextParent[ CP_COMMAND ]->winHide( TRUE );
			m_contextParent[ CP_BUILD_QUEUE ]->winHide( TRUE );
			m_contextParent[ CP_BEACON ]->winHide( TRUE );
			m_contextParent[ CP_UNDER_CONSTRUCTION ]->winHide( TRUE );
			m_contextParent[ CP_OCL_TIMER ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_INFO ]->winHide( TRUE );
			m_contextParent[ CP_OBSERVER_LIST ]->winHide( FALSE );


			// fill the specific UI info
			populateObserverList();
			break;

		}

		//---------------------------------------------------------------------------------------------
		default:
		{

			DEBUG_CRASH( ("ControlBar::switchToContext, unknown context '%d'", context) );
			break;

		}

	}

	// save our context
	m_currContext = context;

}

void ControlBar::setCommandBarBorder( GameWindow *button, CommandButtonMappedBorderType type)
{
	if(!button)
		return;

	switch( type )
	{
		case COMMAND_BUTTON_BORDER_BUILD:
		{
			GadgetButtonSetBorder(button, m_commandButtonBorderBuildColor);
			break;
		}
		//-------------------------------------------------------------------------------------------------
		case COMMAND_BUTTON_BORDER_UPGRADE:
		{
			GadgetButtonSetBorder(button, m_commandButtonBorderUpgradeColor );
			break;
		}
		//-------------------------------------------------------------------------------------------------
		case COMMAND_BUTTON_BORDER_ACTION:
		{
			GadgetButtonSetBorder(button, m_commandButtonBorderActionColor);
			break;
		}
		//-------------------------------------------------------------------------------------------------
		case COMMAND_BUTTON_BORDER_SYSTEM:
		{
			GadgetButtonSetBorder(button, m_commandButtonBorderSystemColor);
			break;
		}

		//-------------------------------------------------------------------------------------------------
		case COMMAND_BUTTON_BORDER_NONE:
		default:
			GadgetButtonSetBorder(button, GAME_COLOR_UNDEFINED, FALSE);
	}
}

static Bool isImageUpgradeRebornActiveForBuildCommand(const Object* obj, const ImageUpgradeRebornModuleData* data)
{
	if (!obj || !data)
		return FALSE;

	Player* player = obj->getControllingPlayer();
	if (!player)
		return FALSE;

	UpgradeMaskType activationMask;
	UpgradeMaskType conflictingMask;
	data->m_upgradeMuxData.getUpgradeActivationMasks(activationMask, conflictingMask);



	const UpgradeMaskType& playerMask = player->getCompletedUpgradeMask();

	const Bool active = playerMask.testForAll(activationMask);

	DEBUG_LOG(("REBORN ACTIVE CHECK MASK: obj=%p player=%p active=%d\n",
		obj,
		player,
		active));

	return active;
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Preserve INFO hover notifications and tooltips without allowing gadget highlight or activation. */
//-------------------------------------------------------------------------------------------------
static WindowMsgHandledType infoCommandTooltipOnlyInput(GameWindow* window, UnsignedInt msg,
	WindowMsgData mData1, WindowMsgData mData2)
{
	WinInstanceData* instData = window->winGetInstanceData();
	BitClear(instData->m_state, WIN_STATE_HILITED);
	BitClear(instData->m_state, WIN_STATE_SELECTED);
	if ((msg == GWM_MOUSE_ENTERING || msg == GWM_MOUSE_LEAVING) &&
		BitIsSet(instData->getStyle(), GWS_MOUSE_TRACK))
	{
		TheWindowManager->winSendSystemMsg(instData->getOwner(),
			msg == GWM_MOUSE_ENTERING ? GBM_MOUSE_ENTERING : GBM_MOUSE_LEAVING,
			(WindowMsgData)window, mData1);
	}
	// Reborn: Held left clicks bypass the manager's normal tooltip pass; keep INFO text visible while still inside.
	if ((msg == MOUSE_EVENT_NONE || msg == GWM_MOUSE_POS || msg == GWM_LEFT_DOWN ||
		msg == GWM_LEFT_DRAG || msg == GWM_LEFT_UP) && window->winGetTooltipFunc() &&
		window->winPointInWindow((Int)(mData1 & 0xffff), (Int)(mData1 >> 16)))
	{
		window->winGetTooltipFunc()(window, instData, mData1);
	}
	return MSG_HANDLED;
}

//-------------------------------------------------------------------------------------------------
/** Set the command data into the control */
//-------------------------------------------------------------------------------------------------
void ControlBar::setControlCommand( GameWindow *button, const CommandButton *commandButton, Object *contextObj )
{

	// the window must be a gadget button
	if (button->winGetInputFunc() != GadgetPushButtonInput &&
		button->winGetInputFunc() != infoCommandTooltipOnlyInput)
	{
		DEBUG_CRASH(("setControlCommand: Window is not a button"));
		return;
	}

	// sanity
	if (commandButton == nullptr)
	{
		DEBUG_CRASH(("setControlCommand: null commandButton passed in"));
		return;
	}

	// Reborn: Command slots are reused; restore normal input when an INFO slot becomes an actionable command.
	if (button->winGetInputFunc() == infoCommandTooltipOnlyInput || commandButton->getCommandType() == GUI_COMMAND_INFO)
	{
		BitClear(button->winGetInstanceData()->m_state, WIN_STATE_HILITED);
		BitClear(button->winGetInstanceData()->m_state, WIN_STATE_SELECTED);
	}
	button->winSetInputFunc(commandButton->getCommandType() == GUI_COMMAND_INFO ?
		infoCommandTooltipOnlyInput : GadgetPushButtonInput);

	//
	// set the button gadget control to be a normal button or a check like button if
	// the command says it needs one
	//
	if (BitIsSet(commandButton->getOptions(), CHECK_LIKE))
		GadgetButtonEnableCheckLike(button, TRUE, FALSE);
	else
		GadgetButtonEnableCheckLike(button, FALSE, FALSE);

	//
	// set the imagry ... note that for 99% of the command buttons it's sufficient to specify
	// only the disabled, enabled, hilite, and hilite pushed images.  For push-like buttons
	// we actually utilize all the state available to a GameWindow.  We will replicate the
	// hilite pushed image to be the enabled pushed image ... and we will also replicate
	// the disabled image to be the disabled pushed image.  For complete control over all
	// the states of these buttons we would add additional lines to the INI for a command
	// button and store those additional images in the command button
	//
	//if( commandButton->getButtonImage() )
	//	GadgetButtonSetEnabledImage( button, commandButton->getButtonImage() );
	CommandButton* mutableButton = const_cast<CommandButton*>(commandButton);
	mutableButton->clearRuntimeOverrideButtonImage();

	const Image* effectiveImage = commandButton->getButtonImage();

	if (commandButton->getCommandType() == GUI_COMMAND_UNIT_BUILD)
	{
		const ThingTemplate* buildThing = commandButton->getThingTemplate();
		Player* selectedPlayer = nullptr;

		if (contextObj)
			selectedPlayer = contextObj->getControllingPlayer();

		 ////DEBUG_LOG(("REBORN BUILD START: cmd=%s buildThing=%s contextObj=%p selectedPlayer=%p original=%p\n",
			////commandButton->getName().str(),
			////buildThing ? buildThing->getName().str() : "<null>",
			////contextObj,
			////selectedPlayer,
			////commandButton->getButtonImage()));

		if (buildThing)
		{
			const ImageUpgradeRebornModuleData* rebornData = buildThing->friend_getImageUpgradeRebornModuleData();

			////DEBUG_LOG(("REBORN BUILD DATA: cmd=%s rebornData=%p\n",
			////	commandButton->getName().str(),
			////	rebornData));

			if (rebornData)
			{
				Bool active = isImageUpgradeRebornActiveForBuildCommand(contextObj, rebornData);
				const Image* rebornCommandButtonImage = rebornData->getResolvedNewCommandButtonImage();
				const Image* rebornButtonImage = rebornCommandButtonImage ? rebornCommandButtonImage : rebornData->getResolvedNewButtonImage();

				////DEBUG_LOG(("REBORN BUILD CHECK: cmd=%s active=%d rebornButtonImage=%p\n",
				////	commandButton->getName().str(),
				////	active,
				////	rebornButtonImage));

				CommandButton* mutableButton = const_cast<CommandButton*>(commandButton);

				if (active && rebornButtonImage)
				{
					effectiveImage = rebornButtonImage;
					mutableButton->setRuntimeOverrideButtonImage(rebornButtonImage);
				}
				else
				{
					mutableButton->clearRuntimeOverrideButtonImage();
				}
			}
		}
	}

	if (commandButton->getName().compareNoCase("Command_ScuttleCombatBike") == 0 && contextObj)
	{
		ContainModuleInterface* contain = contextObj->getContain();

		if (contain)
		{
			const Object* rider = contain->friend_getRider();

			if (rider)
			{
				const Image* riderPortrait = rider->getTemplate()->getSelectedPortraitImage();

				if (riderPortrait)
				{
					effectiveImage = riderPortrait;
					mutableButton->setRuntimeOverrideButtonImage(riderPortrait);
				}
			}
		}
	}

	if (effectiveImage)
	{
		GadgetButtonSetEnabledImage(button, effectiveImage);
		GadgetButtonSetDisabledImage(button, effectiveImage);
		GadgetButtonSetDisabledSelectedImage(button, effectiveImage);
		GadgetButtonSetHiliteImage(button, effectiveImage);
		GadgetButtonSetHiliteSelectedImage(button, effectiveImage);
		GadgetButtonSetEnabledSelectedImage(button, effectiveImage);
	}

	////DEBUG_LOG(("REBORN BUILD FINAL: cmd=%s final=%p\n",
	////	commandButton->getName().str(),
	////	effectiveImage));

	//if( commandButton->getDisabledImage() )
	//{
	//	GadgetButtonSetDisabledImage( button, commandButton->getDisabledImage() );
	//	GadgetButtonSetDisabledSelectedImage( button, commandButton->getDisabledImage() );
	//}  //end if
	//if( commandButton->getHiliteImage() )
	//	GadgetButtonSetHiliteImage( button, commandButton->getHiliteImage() );
	//if( commandButton->getPushedImage() )
	//{
	//	GadgetButtonSetHiliteSelectedImage( button, commandButton->getPushedImage() );
	//	GadgetButtonSetEnabledSelectedImage( button, commandButton->getPushedImage() );
	//}  // end if

	// set the text
	if (commandButton->getTextLabel().isEmpty() == FALSE || !commandButton->getScienceVec().empty())
		button->winSetTooltipFunc(commandButtonTooltip);
	else
		GadgetButtonSetText(button, L"");

	// save the command in the user data of the window
	GadgetButtonSetData(button, (void*)commandButton);
	//button->winSetUserData( commandButton );

	setCommandBarBorder(button, commandButton->getCommandButtonMappedBorderType());

	// Reborn: Read-only observer shortcuts must not register gameplay hotkeys.
	if (TheHotKeyManager && !(m_isObserverCommandBar && isSpecialPowerShortcutWindow(button)))
	{
		AsciiString hotKey =	TheHotKeyManager->searchHotKey(commandButton->getTextLabel());
		if(hotKey.isNotEmpty())
			TheHotKeyManager->addHotKey(button, hotKey);
	}
	GadgetButtonSetAltSound(button, "GUICommandBarClick");

}

void ControlBar::setControlCommand(GameWindow* button, const CommandButton* commandButton)
{
	Object* contextObj = nullptr;
	if (m_currentSelectedDrawable)
		contextObj = m_currentSelectedDrawable->getObject();

	setControlCommand(button, commandButton, contextObj);
}

//-------------------------------------------------------------------------------------------------
void CommandButton::cacheButtonImage()
{
	if (!TheMappedImageCollection) {
		return;
	}
	if( m_buttonImageName.isNotEmpty() )
	{
		m_buttonImage = TheMappedImageCollection->findImageByName( m_buttonImageName );
		DEBUG_ASSERTCRASH( m_buttonImage, ("CommandButton: %s is looking for button image %s but can't find it. Skipping...", m_name.str(), m_buttonImageName.str() ) );
		m_buttonImageName.clear();	// we're done with this, so nuke it
	}
}

//-------------------------------------------------------------------------------------------------
/** post process step, after all commands and command sets are loaded */
//-------------------------------------------------------------------------------------------------
void ControlBar::postProcessCommands()
{
	for ( CommandButton *button = m_commandButtons; button; button = button->friend_getNext() )
	{
		button->cacheButtonImage();
	}
}

//-------------------------------------------------------------------------------------------------
/** set the command for the button identified by the window name
	* NOTE that parent may be nullptr, it only helps to speed up the search for a particular
	* window ID */
//-------------------------------------------------------------------------------------------------
void ControlBar::setControlCommand( const AsciiString& buttonWindowName, GameWindow *parent,
																		const CommandButton *commandButton )
{
	UnsignedInt winID = TheNameKeyGenerator->nameToKey( buttonWindowName );
	GameWindow *win = TheWindowManager->winGetWindowFromId( parent, winID );

	if( win == nullptr )
	{

		DEBUG_CRASH( ("setControlCommand: Unable to find window '%s'", buttonWindowName.str()) );
		return;

	}

	// call the workhorse
	setControlCommand( win, commandButton );

}

//-------------------------------------------------------------------------------------------------
/** show/hide the portrait window image */
//-------------------------------------------------------------------------------------------------
void ControlBar::setPortraitByImage( const Image *image )
{

	if( image )
	{
		m_rightHUDUnitSelectParent->winHide(FALSE);
		m_rightHUDCameoWindow->winSetEnabledImage( 0, image );
		//m_rightHUDWindow->winSetEnabledImage( 0, image );
		m_rightHUDWindow->winClearStatus( WIN_STATUS_IMAGE );
		m_rightHUDCameoWindow->winSetStatus( WIN_STATUS_IMAGE );
		//for(Int i = 0; i < MAX_UPGRADE_CAMEO_UPGRADES; ++i)
		//	m_rightHUDUpgradeCameos[i]->winHide(TRUE);
		for (Int i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; ++i)
		{
			m_rightHUDUpgradeTooltipTemplates[i] = nullptr;
			m_rightHUDUpgradeCameos[i]->winSetTooltipFunc(nullptr);
			m_rightHUDUpgradeCameos[i]->winHide(TRUE);
		}

	}
	else
	{
		m_rightHUDWindow->winSetStatus( WIN_STATUS_IMAGE );
		m_rightHUDCameoWindow->winClearStatus( WIN_STATUS_IMAGE );
		m_rightHUDUnitSelectParent->winHide(TRUE);
		//for(Int i = 0; i < MAX_UPGRADE_CAMEO_UPGRADES; ++i)
		//	m_rightHUDUpgradeCameos[i]->winHide(TRUE);
		for (Int i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; ++i)
		{
			m_rightHUDUpgradeTooltipTemplates[i] = nullptr;
			m_rightHUDUpgradeCameos[i]->winSetTooltipFunc(nullptr);
			m_rightHUDUpgradeCameos[i]->winHide(TRUE);
		}
		//m_rightHUDWindow->winSetEnabledImage( 0, image );
		//m_rightHUDWindow->winSetStatus( WIN_STATUS_IMAGE );

	}

}

//-------------------------------------------------------------------------------------------------
/** show/hide the portrait image by object.  We like to use this method as opposed to the
	* plain image one above so that we can build more intelligence into what portrait to
	* show for an object given its current state or object type */
//-------------------------------------------------------------------------------------------------
void ControlBar::setPortraitByObject( Object *obj )
{

	if( obj )
	{

		m_rightHUDPortraitObjectID = obj->getID();

		if( obj->isKindOf( KINDOF_SHOW_PORTRAIT_WHEN_CONTROLLED ) && !obj->isLocallyControlled() )
		{
			//Handles civ vehicles without terrorists in them
			setPortraitByObject( nullptr );
			return;
		}

		const ThingTemplate *thing = obj->getTemplate();
		Player *player = obj->getControllingPlayer();



		//If we have an enemy stealth disguised unit, swap portraits!
		Drawable *draw = obj->getDrawable();
		if( draw && draw->getStealthLook() == STEALTHLOOK_DISGUISED_ENEMY )
		{
			thing = draw->getTemplate();
			if( thing->isKindOf( KINDOF_SHOW_PORTRAIT_WHEN_CONTROLLED ) )
			{
				//If a bomb truck disguises as a civ vehicle, don't use it's portrait (or else you'll see the terrorist).
				setPortraitByObject( nullptr );
				return;
			}
			StealthUpdate *stealth = obj->getStealth();
			if( stealth && stealth->isDisguised() )
			{
				//Fake player upgrades too!
				player = ThePlayerList->getNthPlayer( stealth->getDisguisedPlayerIndex() );
			}
		}

		//const Image* portrait = thing->getSelectedPortraitImage();
		const Image* portrait = nullptr;

				ImageUpgradeReborn* imageUpgrade = obj ? obj->getImageUpgradeReborn() : nullptr;

		if (imageUpgrade && imageUpgrade->getNewSelectPortraitImage())
		{
			portrait = imageUpgrade->getNewSelectPortraitImage();
		}
		else
		{
			portrait = thing->getSelectedPortraitImage();
		}



		m_rightHUDUnitSelectParent->winHide(FALSE);
		// enable the window window as an image window and set the image
		m_rightHUDCameoWindow->winSetEnabledImage( 0, portrait );
		m_rightHUDCameoWindow->winSetTooltipFunc(selectedUnitCameoTooltip);
		//Display the veterancy rank of the object on the portrait.
		const Image *image = calculateVeterancyOverlayForObject( obj );
		GadgetButtonDrawOverlayImage( m_rightHUDCameoWindow, image );

		//m_rightHUDWindow->winSetEnabledImage( 0, portrait );
		m_rightHUDWindow->winClearStatus( WIN_STATUS_IMAGE );
		m_rightHUDCameoWindow->winSetStatus( WIN_STATUS_IMAGE );

		for (Int i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; ++i)
		{
			AsciiString upgradeName = thing->getUpgradeCameoName(i);

			if (upgradeName.isEmpty())
			{
				m_rightHUDUpgradeTooltipTemplates[i] = nullptr;
				m_rightHUDUpgradeCameos[i]->winSetTooltipFunc(nullptr);
				m_rightHUDUpgradeCameos[i]->winHide(TRUE);
				continue;
			}

			const UpgradeTemplate* ut = TheUpgradeCenter->findUpgrade(upgradeName);
			if (!ut)
			{
				m_rightHUDUpgradeTooltipTemplates[i] = nullptr;
				m_rightHUDUpgradeCameos[i]->winSetTooltipFunc(nullptr);
				m_rightHUDUpgradeCameos[i]->winHide(TRUE);
				continue;
			}

			m_rightHUDUpgradeTooltipTemplates[i] = ut;

			m_rightHUDUpgradeCameos[i]->winHide(FALSE);
			m_rightHUDUpgradeCameos[i]->winSetEnabledImage(0, ut->getButtonImage());
			m_rightHUDUpgradeCameos[i]->winSetTooltipFunc(unitUpgradeTooltip);

			if (obj->hasUpgrade(ut))
			{
				m_rightHUDUpgradeCameos[i]->winEnable(TRUE);
			}
			else if (player && player->hasUpgradeComplete(ut))
			{
				m_rightHUDUpgradeCameos[i]->winEnable(TRUE);
			}
			else
			{
				m_rightHUDUpgradeCameos[i]->winEnable(FALSE);
			}
		}


	}
	else
	{
		m_rightHUDPortraitObjectID = INVALID_ID;

		m_rightHUDUnitSelectParent->winHide(TRUE);
		m_rightHUDWindow->winSetStatus( WIN_STATUS_IMAGE );
		m_rightHUDCameoWindow->winClearStatus( WIN_STATUS_IMAGE );
		//for(Int i = 0; i < MAX_UPGRADE_CAMEO_UPGRADES; ++i)
		//	m_rightHUDUpgradeCameos[i]->winHide(TRUE);
		for (Int i = 0; i < MAX_RIGHT_HUD_UPGRADE_CAMEOS; ++i)
		{
			m_rightHUDUpgradeTooltipTemplates[i] = nullptr;
			m_rightHUDUpgradeCameos[i]->winSetTooltipFunc(nullptr);
			m_rightHUDUpgradeCameos[i]->winHide(TRUE);
		}

		//Clear any overlay the portrait had on it.
		GadgetButtonDrawOverlayImage( m_rightHUDCameoWindow, nullptr );
	}

}

// ------------------------------------------------------------------------------------------------
/** Show a rally point marker at the world location specified.  If no location is specified
	* any marker that we might have visible is hidden */
// ------------------------------------------------------------------------------------------------
void ControlBar::showRallyPoint(const Coord3D* loc)
{
	// if loc is null, destroy any rally point drawable we have shown
	if (loc == nullptr)
	{
		// destroy rally point drawable if present
		if (m_rallyPointDrawableID != INVALID_DRAWABLE_ID)
			TheGameClient->destroyDrawable(TheGameClient->findDrawableByID(m_rallyPointDrawableID));

		m_rallyPointDrawableID = INVALID_DRAWABLE_ID;
		return;
	}

	Drawable* marker = nullptr;

	// create a rally point drawable if necessary
	if (m_rallyPointDrawableID == INVALID_DRAWABLE_ID)
	{
		const ThingTemplate* ttn = TheThingFactory->findTemplate("RallyPointMarker");
		if (!ttn)
		{
			return;
		}

		marker = TheThingFactory->newDrawable(ttn);
		DEBUG_ASSERTCRASH(marker, ("showRallyPoint: Unable to create rally point drawable"));
		marker->setDrawableStatus(DRAWABLE_STATUS_NO_SAVE);
		m_rallyPointDrawableID = marker->getID();
	}
	else
		marker = TheGameClient->findDrawableByID(m_rallyPointDrawableID);

	// sanity
	DEBUG_ASSERTCRASH(marker, ("showRallyPoint: No rally point marker found"));

	// set the position of the rally point drawable to the position passed in
	marker->setPosition(loc);
	marker->setOrientation(TheGlobalData->m_downwindAngle); // To blow down wind -- ML

	// set the marker colors to that of the local player
	Player* player = getCurrentlyViewedPlayer();
	if (player)
	{
		if (TheGlobalData->m_timeOfDay == TIME_OF_DAY_NIGHT)
			marker->setIndicatorColor(player->getPlayerNightColor());
		else
			marker->setIndicatorColor(player->getPlayerColor());
	}
}

// ------------------------------------------------------------------------------------------------
/** Show a rally point marker at the world location specified.  If no location is specified
	* any marker that we might have visible is hidden */
// ------------------------------------------------------------------------------------------------
void ControlBar::setControlBarSchemeByPlayer(Player *p)
{
	// Reborn: Reapply fixed visuals on player/observer transitions, including return from a previous match.
	if(m_controlBarSchemeManager)
		m_controlBarSchemeManager->setControlBarSchemeByPlayer(p);

	static NameKeyType buttonPlaceBeaconID = NAMEKEY( "ControlBar.wnd:ButtonPlaceBeacon" );
	static NameKeyType buttonIdleWorkerID = NAMEKEY("ControlBar.wnd:ButtonIdleWorker");
	static NameKeyType buttonGeneralID = NAMEKEY("ControlBar.wnd:ButtonGeneral");
	GameWindow *buttonPlaceBeacon = TheWindowManager->winGetWindowFromId( nullptr, buttonPlaceBeaconID );
	GameWindow *buttonIdleWorker = TheWindowManager->winGetWindowFromId( nullptr, buttonIdleWorkerID );
	GameWindow *buttonGeneral = TheWindowManager->winGetWindowFromId( nullptr, buttonGeneralID );

	if( !p->isPlayerActive() )
	{
		m_isObserverCommandBar = TRUE;
		switchToContext( CB_CONTEXT_OBSERVER_LIST, nullptr );
		DEBUG_LOG(("We're loading the Observer Command Bar"));

		if (buttonPlaceBeacon)
			buttonPlaceBeacon->winHide(TRUE);
		if (buttonIdleWorker)
			buttonIdleWorker->winHide(TRUE);
		if (buttonGeneral)
			buttonGeneral->winEnable(FALSE);
	}
	else
	{
		switchToContext( CB_CONTEXT_NONE, nullptr );
		m_isObserverCommandBar = FALSE;

		if (buttonPlaceBeacon)
			buttonPlaceBeacon->winHide(
			(TheGameLogic->getGameMode() != GAME_LAN && TheGameLogic->getGameMode() != GAME_INTERNET) ||
			!TheGameInfo->isMultiPlayer());
		if (buttonIdleWorker)
			buttonIdleWorker->winHide(FALSE);
		if (buttonGeneral)
		{
			buttonGeneral->winHide(FALSE);
			buttonGeneral->winEnable(TRUE);
		}
	}
	switchControlBarStage(CONTROL_BAR_STAGE_DEFAULT);
	// Reborn: The observer template and its clickable parents differ from the player bar.
	refreshCustomAppearance();
}

void ControlBar::setControlBarSchemeByPlayerTemplate( const PlayerTemplate *pt)
{
	if(m_controlBarSchemeManager)
		m_controlBarSchemeManager->setControlBarSchemeByPlayerTemplate(pt);

	static NameKeyType buttonPlaceBeaconID = NAMEKEY( "ControlBar.wnd:ButtonPlaceBeacon" );
	static NameKeyType buttonIdleWorkerID = NAMEKEY("ControlBar.wnd:ButtonIdleWorker");
	static NameKeyType buttonGeneralID = NAMEKEY("ControlBar.wnd:ButtonGeneral");
	GameWindow *buttonPlaceBeacon = TheWindowManager->winGetWindowFromId( nullptr, buttonPlaceBeaconID );
	GameWindow *buttonIdleWorker = TheWindowManager->winGetWindowFromId( nullptr, buttonIdleWorkerID );
	GameWindow *buttonGeneral = TheWindowManager->winGetWindowFromId( nullptr, buttonGeneralID );

	if(pt == ThePlayerTemplateStore->findPlayerTemplate(TheNameKeyGenerator->nameToKey("FactionObserver")))
	{
		m_isObserverCommandBar = TRUE;
		switchToContext( CB_CONTEXT_OBSERVER_LIST, nullptr );
		DEBUG_LOG(("We're loading the Observer Command Bar"));

		if (buttonPlaceBeacon)
			buttonPlaceBeacon->winHide(TRUE);
		if (buttonIdleWorker)
			buttonIdleWorker->winHide(TRUE);
		if (buttonGeneral)
			buttonGeneral->winEnable(FALSE);
	}
	else
	{
		switchToContext( CB_CONTEXT_NONE, nullptr );
		m_isObserverCommandBar = FALSE;

		if (buttonPlaceBeacon)
			buttonPlaceBeacon->winHide(
			(TheGameLogic->getGameMode() != GAME_LAN && TheGameLogic->getGameMode() != GAME_INTERNET) ||
			!TheGameInfo->isMultiPlayer());
		if (buttonIdleWorker)
			buttonIdleWorker->winHide(FALSE);
		if (buttonGeneral)
		{
			buttonGeneral->winHide(FALSE);
			buttonGeneral->winEnable(TRUE);
		}
	}
	switchControlBarStage(CONTROL_BAR_STAGE_DEFAULT);
	// Reborn: Surrender and replay setup must apply the observer skin as well as its scheme.
	refreshCustomAppearance();

	hidePurchaseScience();
}

void ControlBar::setControlBarSchemeByName(const AsciiString& name)
{
	if(m_controlBarSchemeManager)
		m_controlBarSchemeManager->setControlBarScheme( name );
		switchControlBarStage(CONTROL_BAR_STAGE_DEFAULT);

}

void ControlBar::preloadAssets( TimeOfDay timeOfDay )
{
	if (m_controlBarSchemeManager)
		m_controlBarSchemeManager->preloadAssets( timeOfDay );
}

void ControlBar::updateBuildQueueDisabledImages( const Image *image )
{
	if(!image)
		return;
	// We have to do this because the build queue data might have been reset
	static NameKeyType buildQueueIDs[ MAX_BUILD_QUEUE_BUTTONS ];
	static Bool idsInitialized = FALSE;
	Int i;

	// get name key ids for the build queue buttons
	if( idsInitialized == FALSE )
	{
		AsciiString buttonName;

		for( i = 0; i < MAX_BUILD_QUEUE_BUTTONS; i++ )
		{

			buttonName.format( "ControlBar.wnd:ButtonQueue%02d", i + 1 );
			buildQueueIDs[ i ] = TheNameKeyGenerator->nameToKey( buttonName );

		}

		idsInitialized = TRUE;

	}

	// get window pointers to all the buttons for the build queue
	for( i = 0; i < MAX_BUILD_QUEUE_BUTTONS; i++ )
	{

		// get window commented out cause I believe we already set this.  We'll see in a few minutes
		m_queueData[ i ].control = TheWindowManager->winGetWindowFromId( m_contextParent[ CP_BUILD_QUEUE ],
																																		 buildQueueIDs[ i ] );

		GadgetButtonSetDisabledImage( m_queueData[ i ].control, image );

	}

}

void ControlBar::updateRightHUDImage( const Image *image )
{
	if(!m_rightHUDWindow || !image)
		return;
	m_rightHUDWindow->winSetEnabledImage(0, image);

}

void ControlBar::updateBuildUpClockColor( Color color)
{
	m_buildUpClockColor = color;
}



void ControlBar::updateCommandBarBorderColors(Color build, Color action, Color upgrade, Color system )
{
	m_commandButtonBorderBuildColor = build;
	m_commandButtonBorderActionColor = action;
	m_commandButtonBorderUpgradeColor = upgrade;
	m_commandButtonBorderSystemColor = system;
}

// ---------------------------------------------------------------------------------------
// hides the communicator button
void ControlBar::hideCommunicator( Bool b )
{
	//sanity
	if( m_communicatorButton != nullptr )
		m_communicatorButton->winHide( b );
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Draw a bottom-left shortcut badge after the command button's normal image and overlays. */
//-------------------------------------------------------------------------------------------------
void ControlBar::drawCommandButtonShortcut(GameWindow *window)
{
	if (!m_showShortcutsOnButtons || !window || window->winIsHidden() ||
		!TheDisplay || !TheDisplayStringManager || !TheFontLibrary || !TheHotKeyManager)
		return;

	Int slot = 0;
	// Reborn: The construction cancel button is separate from the fourteen command slots.
	while (slot < MAX_COMMAND_SHORTCUT_BADGES - 1 && m_commandWindows[slot] != window)
		++slot;
	if (slot == MAX_COMMAND_SHORTCUT_BADGES - 1)
	{
		if (window->winGetWindowId() != TheNameKeyGenerator->nameToKey("ControlBar.wnd:ButtonCancelConstruction") ||
			window->winGetParent() != m_contextParent[CP_UNDER_CONSTRUCTION])
			return;
	}

	const CommandButton *command = static_cast<const CommandButton *>(GadgetButtonGetData(window));
	if (!command || command->getTextLabel().isEmpty())
		return;
	AsciiString hotKey = TheHotKeyManager->searchHotKey(command->getTextLabel());
	if (hotKey.isEmpty())
		return;
	// Reborn: Uppercase is cosmetic only; keyboard binding lookup remains unchanged.
	hotKey.toUpper();

	ICoord2D start, size;
	window->winGetScreenPosition(&start.x, &start.y);
	window->winGetSize(&size.x, &size.y);
	start.x += window->winGetInstanceData()->m_imageOffset.x;
	start.y += window->winGetInstanceData()->m_imageOffset.y;
	if (size.x < 16 || size.y < 16)
		return;

	Int fontSize = size.y * 3 / 10;
	if (fontSize < 8)
		fontSize = 8;
	GameFont *font = TheFontLibrary->getFont(AsciiString("Arial"), fontSize, TRUE);
	if (!font)
		return;
	DisplayString *&label = m_commandShortcutStrings[slot];
	Bool measureInk = !label;
	if (!label)
		label = TheDisplayStringManager->newDisplayString();
	if (!label)
		return;
	UnicodeString text;
	text.translate(hotKey);
	if (label->getFont() != font)
	{
		label->setFont(font);
		measureInk = TRUE;
	}
	if (label->getText() != text)
	{
		label->setText(text);
		measureInk = TRUE;
	}

	Int textWidth, textHeight;
	label->getSize(&textWidth, &textHeight);
	IRegion2D &ink = m_commandShortcutInkBounds[slot];
	// Reborn: Measure only when the letter or font changes, never rasterize every frame.
	if (measureInk && !label->getSingleGlyphInkBounds(&ink))
	{
		ink.lo.x = ink.lo.y = 0;
		ink.hi.x = textWidth;
		ink.hi.y = textHeight;
	}
	const Int padding = size.y >= 48 ? 2 : 1;
	// Reborn: Trim empty font space from the top/right while preserving the bottom-left anchor.
	const Int inkWidth = ink.hi.x - ink.lo.x;
	const Int inkHeight = ink.hi.y - ink.lo.y;
	Int boxWidth = inkWidth + padding * 2 + 2;
	const Int boxHeight = inkHeight + padding * 2 + 2;
	if (boxWidth < boxHeight)
		boxWidth = boxHeight;
	if (boxWidth > size.x - 4 || boxHeight > size.y - 4)
		return;
	const Int x = start.x + 2;
	const Int y = start.y + size.y - boxHeight - 2;
	const Bool enabled = BitIsSet(window->winGetStatus(), WIN_STATUS_ENABLED);
	// Reborn: Follow the same hover/selected states as the button, without washing out the letter.
	const UnsignedInt state = window->winGetInstanceData()->getState();
	const Bool highlighted = enabled && BitIsSet(state, WIN_STATE_HILITED);
	const Bool pressed = enabled && BitIsSet(state, WIN_STATE_SELECTED);
	// Reborn: Match the active layout's configured tooltip border, retaining disabled gray.
	Color border = GameMakeColor(140, 140, 140, 255);
	if (enabled && TheMouse)
	{
		const RGBAColorInt &tooltipBorder = UseGeneralsLayout() ?
			TheMouse->m_tooltipColorBorderGen : TheMouse->m_tooltipColorBorder;
		// Reborn: Lighten the configured theme color slightly on hover or selection.
		const UnsignedInt brighten = highlighted ? 4 : (pressed ? 6 : 0);
		border = GameMakeColor(
			tooltipBorder.red + (brighten ? (255 - tooltipBorder.red) / brighten : 0),
			tooltipBorder.green + (brighten ? (255 - tooltipBorder.green) / brighten : 0),
			tooltipBorder.blue + (brighten ? (255 - tooltipBorder.blue) / brighten : 0), tooltipBorder.alpha);
	}
	// Reborn: Keep disabled badges muted; hover brightens text and pressing subtly lifts the background.
	const Color letter = !enabled ? GameMakeColor(175, 175, 175, 255) :
		(highlighted || pressed ? GameMakeColor(255, 255, 255, 255) : GameMakeColor(255, 255, 230, 255));
	const Color background = pressed ? GameMakeColor(36, 36, 36, 245) : GameMakeColor(0, 0, 0, 230);
	TheDisplay->drawFillRect(x, y, boxWidth, boxHeight, background);
	TheDisplay->drawOpenRect(x, y, boxWidth, boxHeight, 1, border);
	// Reborn: Center the visible uppercase letter rather than the font's full line rectangle.
	label->draw(x + (boxWidth - inkWidth) / 2 - ink.lo.x, y + (boxHeight - inkHeight) / 2 - ink.lo.y,
		letter, GameMakeColor(0, 0, 0, 0), 0, 0);
}

// ---------------------------------------------------------------------------------------
void ControlBar::setGlobalCommunicatorButtonEnabled(Bool enabled)
{
	m_globalCommunicatorButtonEnabled = enabled;
	updateGlobalCommunicatorButtonVisibility();
}

// ---------------------------------------------------------------------------------------
Bool ControlBar::canShowGlobalCommunicatorButton() const
{
	return m_globalCommunicatorButtonEnabled &&
		TheGameLogic &&
		TheInGameUI &&
		(!TheShell || !TheShell->isShellActive()) &&
		!TheGameLogic->isLoadingMap() &&
		!TheGameLogic->isClearingGameData() &&
		TheGameLogic->isInInteractiveGame() &&
		(TheInGameUI->getInputEnabled() ||
			(TheGameLogic->isGamePaused() && TheGameLogic->getInputEnabledMemory()));
}

// ---------------------------------------------------------------------------------------
void ControlBar::updateGlobalCommunicatorButtonImage()
{
	if (!m_globalCommunicatorButton || !TheMappedImageCollection)
		return;

	const Int status = GameSpyGetCommunicatorConnectionStatus();
	const Bool hasUnreadMessages =
		status == GSCOMMUNICATOR_CONNECTED && GameSpyHasUnreadCommunicatorMessages();
	Int animationFrame = -1;
	const UnsignedInt now = timeGetTime();

	if (status == GSCOMMUNICATOR_CONNECTING)
	{
		if (m_globalCommunicatorConnectionStatus != status)
		{
			animationFrame = 0;
			m_globalCommunicatorAnimationTime = now;
		}
		else
		{
			animationFrame = m_globalCommunicatorAnimationFrame;
			if (now - m_globalCommunicatorAnimationTime >= 300)
			{
				const UnsignedInt elapsedFrames = (now - m_globalCommunicatorAnimationTime) / 300;
				animationFrame = (animationFrame + elapsedFrames) % 4;
				m_globalCommunicatorAnimationTime += elapsedFrames * 300;
			}
		}
	}
	else if (hasUnreadMessages)
	{
		// Reborn: Blink between connected and notification artwork while a GO direct message is unread.
		if (m_globalCommunicatorConnectionStatus != status || m_globalCommunicatorAnimationFrame < 0)
		{
			animationFrame = 0;
			m_globalCommunicatorAnimationTime = now;
		}
		else
		{
			animationFrame = m_globalCommunicatorAnimationFrame;
			if (now - m_globalCommunicatorAnimationTime >= 500)
			{
				const UnsignedInt elapsedFrames = (now - m_globalCommunicatorAnimationTime) / 500;
				animationFrame = (animationFrame + elapsedFrames) % 2;
				m_globalCommunicatorAnimationTime += elapsedFrames * 500;
			}
		}
	}

	if (m_globalCommunicatorConnectionStatus == status &&
		m_globalCommunicatorAnimationFrame == animationFrame)
	{
		return;
	}

	const char *imageName = "GOCommunicator";
	if (status == GSCOMMUNICATOR_NO_INTERNET)
	{
		imageName = "GOCommunicatorNC";
	}
	else if (status == GSCOMMUNICATOR_CONNECTED)
	{
		// Reborn: Frame zero presents the unread artwork; frame one returns to the normal connected image.
		imageName = hasUnreadMessages && animationFrame == 0
			? "GOCommunicatorNotification"
			: "GOCommunicatorConnected";
	}
	else if (status == GSCOMMUNICATOR_CONNECTING)
	{
		static const char *connectingImages[] =
		{
			"GOCommunicatorConnecting1",
			"GOCommunicatorConnecting2",
			"GOCommunicatorConnecting3",
			"GOCommunicatorConnecting4"
		};
		imageName = connectingImages[animationFrame];
	}

	const Image *image = TheMappedImageCollection->findImageByName(imageName);
	if (image)
	{
		m_globalCommunicatorButton->winSetEnabledImage(0, image);
		m_globalCommunicatorButton->winSetDisabledImage(0, image);
		m_globalCommunicatorButton->winSetHiliteImage(0, image);
		m_globalCommunicatorButton->winSetHiliteImage(1, image);
	}

	m_globalCommunicatorConnectionStatus = status;
	m_globalCommunicatorAnimationFrame = animationFrame;
}

// ---------------------------------------------------------------------------------------
void ControlBar::updateGlobalCommunicatorButtonVisibility()
{
	if (!m_globalCommunicatorButtonParent)
		return;

	const Bool shouldHide = !canShowGlobalCommunicatorButton();
	if (m_globalCommunicatorButtonParent->winIsHidden() == shouldHide)
		return;

	if (shouldHide)
	{
		if (m_globalCommunicatorAnimateWindowManager)
			m_globalCommunicatorAnimateWindowManager->reset();
		m_globalCommunicatorButtonParent->winHide(TRUE);
	}
	else
	{
		m_globalCommunicatorButtonParent->winHide(FALSE);
		if (m_globalCommunicatorAnimateWindowManager && TheGlobalData->m_animateWindows)
		{
			m_globalCommunicatorAnimateWindowManager->reset();
			m_globalCommunicatorAnimateWindowManager->registerGameWindow(
				m_globalCommunicatorButtonParent, WIN_ANIMATION_SLIDE_LEFT, TRUE, 1000);
		}
	}
}

// ---------------------------------------------------------------------------------------
// Outside hook so when the genera's head is pushed, we can switch to the purchase science
// context
void ControlBar::updatePurchaseScience()
{
//	if(m_generalsScreenAnimate && TheGlobalData->m_animateWindows)
//	{
//		Bool wasFinished = m_generalsScreenAnimate->isFinished();
//		m_generalsScreenAnimate->update();
//		if (m_generalsScreenAnimate->isFinished() && !wasFinished && m_generalsScreenAnimate->isReversed())
//			m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide(TRUE);
//	}
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Theme only the original observer science window for the watched player's base faction. */
//-------------------------------------------------------------------------------------------------
static void applyObserverScienceTheme(GameWindow* window, Player* player)
{
	if (UseCustomControlBar() || !window || !player || !TheMappedImageCollection) return;
	const AsciiString side = player->getBaseSide();
	const char* name = side.compareNoCase("USA") == 0 ? "GeneralsPowerWindow_American" :
		side.compareNoCase("GLA") == 0 ? "GeneralsPowerWindow_GLA" : "GeneralsPowerMenu_China";
	const Image* image = TheMappedImageCollection->findImageByName(name);
	if (!image) return;
	window->winSetEnabledImage(0, image);
	// Reborn: Original faction schemes all use the same 800x600 science layout reference.
	window->winSetSize(image->getImageWidth() * TheDisplay->getWidth() / 800,
		image->getImageHeight() * TheDisplay->getHeight() / 600);
}

void ControlBar::showPurchaseScience()
{

	if(TheScriptEngine->isGameEnding())
		return;
	// Reborn: Observer science panels are tied to the selected player and close when that selection is cleared.
	Player* player = m_isObserverCommandBar ? getObserverLookAtPlayer() : ThePlayerList->getLocalPlayer();
	if (!player || !player->getPlayerTemplate() ||
		player->getPlayerTemplate()->getPurchaseScienceCommandSetRank1().isEmpty() ||
		player->getPlayerTemplate()->getPurchaseScienceCommandSetRank3().isEmpty() ||
		player->getPlayerTemplate()->getPurchaseScienceCommandSetRank8().isEmpty())
	{
		hidePurchaseScience();
		return;
	}
	// Reborn: Player selection changes the original science skin without replacing the observer HUD.
	if (m_isObserverCommandBar) applyObserverScienceTheme(m_contextParent[CP_PURCHASE_SCIENCE], player);
	populatePurchaseScience(player);
	m_genStarFlash = FALSE;
	if(!m_contextParent[ CP_PURCHASE_SCIENCE ]->winIsHidden())
		return;
	//switchToContext(CB_CONTEXT_PURCHASE_SCIENCE, nullptr);
	m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide(FALSE);
	if (TheGlobalData->m_animateWindows)
		TheTransitionHandler->setGroup("GenExpFade");
		//m_generalsScreenAnimate->registerGameWindow( m_contextParent[ CP_PURCHASE_SCIENCE ], WIN_ANIMATION_SLIDE_TOP, TRUE, 200 );

}

void ControlBar::hidePurchaseScience()
{
	if(m_contextParent[ CP_PURCHASE_SCIENCE ]->winIsHidden())
		return;

	if( m_contextParent[ CP_PURCHASE_SCIENCE ] )
	{
		m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
	}
//	if (!TheGlobalData->m_animateWindows)
//		{
//			if( m_contextParent[ CP_PURCHASE_SCIENCE ] )
//			{
//				m_contextParent[ CP_PURCHASE_SCIENCE ]->winHide( TRUE );
//			}
//		}
//		else
//		{
//			//if (m_generalsScreenAnimate->isFinished())
//			if(TheTransitionHandler->isFinished())
//				TheTransitionHandler->reverse("GenExpFade");
//				//m_generalsScreenAnimate->reverseAnimateWindow();
//		}
}

void ControlBar::togglePurchaseScience()
{
	if(m_contextParent[ CP_PURCHASE_SCIENCE ]->winIsHidden())
		showPurchaseScience();
	else
		hidePurchaseScience();
}

void ControlBar::toggleControlBarStage()
{
	if(m_currentControlBarStage == CONTROL_BAR_STAGE_DEFAULT )
		switchControlBarStage(CONTROL_BAR_STAGE_LOW);
	else
		switchControlBarStage(CONTROL_BAR_STAGE_DEFAULT);
}

// Functions for repositioning/resizing the control bar
void ControlBar::switchControlBarStage( ControlBarStages stage )
{
	if(stage < CONTROL_BAR_STAGE_DEFAULT || stage >= MAX_CONTROL_BAR_STAGES)
		return;
	switch (stage) {
	case CONTROL_BAR_STAGE_DEFAULT:
		setDefaultControlBarConfig();
		break;
//	case CONTROL_BAR_STAGE_SQUISHED:
//		setSquishedControlBarConfig();
//		break;
	case CONTROL_BAR_STAGE_LOW:
		setLowControlBarConfig();
		break;
	case CONTROL_BAR_STAGE_HIDDEN:
		setHiddenControlBar();
		break;
	default:
		DEBUG_CRASH(("ControlBar::switchControlBarStage we were passed in a stage that's not supported %d", stage));
	}

}
void ControlBar::setDefaultControlBarConfig()
{
//	if(m_currentControlBarStage == CONTROL_BAR_STAGE_SQUISHED)
//	{
//		m_controlBarResizer->sizeWindowsDefault();
//		m_controlBarSchemeManager->setControlBarSchemeByPlayerTemplate(ThePlayerList->getLocalPlayer()->getPlayerTemplate(), FALSE);
//	}
	m_currentControlBarStage = CONTROL_BAR_STAGE_DEFAULT;
	setScaledViewportHeight();
	m_contextParent[ CP_MASTER ]->winSetPosition(m_defaultControlBarPosition.x, m_defaultControlBarPosition.y);
	m_contextParent[ CP_MASTER ]->winHide(FALSE);
	repopulateBuildTooltipLayout();
	setUpDownImages();

}

void ControlBar::setSquishedControlBarConfig()
{
	if(m_currentControlBarStage == CONTROL_BAR_STAGE_SQUISHED)
		return;
	m_currentControlBarStage = CONTROL_BAR_STAGE_SQUISHED;
	m_contextParent[ CP_MASTER ]->winSetPosition(m_defaultControlBarPosition.x, m_defaultControlBarPosition.y);

//	m_controlBarResizer->sizeWindowsAlt();
	repopulateBuildTooltipLayout();
	setFullViewportHeight();
	m_controlBarSchemeManager->setControlBarSchemeByPlayerTemplate(ThePlayerList->getLocalPlayer()->getPlayerTemplate(), TRUE);
}

void ControlBar::setLowControlBarConfig()
{
//	if(m_currentControlBarStage == CONTROL_BAR_STAGE_SQUISHED)
//	{
//		m_controlBarResizer->sizeWindowsDefault();
//		m_controlBarSchemeManager->setControlBarSchemeByPlayerTemplate(ThePlayerList->getLocalPlayer()->getPlayerTemplate(), FALSE);
//	}

	m_currentControlBarStage = CONTROL_BAR_STAGE_LOW;
	ICoord2D pos;
	pos.x = m_defaultControlBarPosition.x;
	pos.y = TheDisplay->getHeight() - .1 * TheDisplay->getHeight();
	setFullViewportHeight();
	m_contextParent[ CP_MASTER ]->winSetPosition(pos.x, pos.y);
	m_contextParent[ CP_MASTER ]->winHide(FALSE);
	setUpDownImages();

}

void ControlBar::setHiddenControlBar()
{
	m_currentControlBarStage = CONTROL_BAR_STAGE_HIDDEN;
	m_contextParent[ CP_MASTER ]->winHide(TRUE);
}
// removed from multiplayer test
//void ControlBar::showCommandMarkers()
//{
//	for(Int i =0; i < MAX_COMMANDS_PER_SET; ++i)
//	{
//		if(m_commandWindows[i]->winIsHidden())
//			m_commandMarkers[i]->winHide(FALSE);
//		else
//			m_commandMarkers[i]->winHide(TRUE);
//	}
//}
//
void ControlBar::updateCommandMarkerImage( const Image *image )
{
	// removed from multiplayer branch

//	// we don't mind if the image is null, that way we can not draw anything
	//	for(Int i =0; i < MAX_COMMANDS_PER_SET; ++i)
	//	{
	//		m_commandMarkers[i]->winSetEnabledImage(0, image);
	//	}

}
void ControlBar::updateSlotExitImage( const Image *image )
{
	//Hardcoding values here Not a good thing but there's no other way right now.
	if(!image)
		return;

	//Kris:
	//Other than this being a completely ridiculously retarded idea, I'm not inclined
	//to recode this in a better way, yikes! Btw, I DID NOT CODE THIS! But this is
	//what this does: The button images are overridden by a faction specific icon.
	//The proper way to fix this would be to make a commandbutton option and loop
	//through all buttons on init to replace the icon. We need a system like this
	//for neutral buildings which can have a different empty inventory icon based
	//on the faction player.

	CommandButton *cmdButton = findNonConstCommandButton( "Command_StructureExit" );
	if(cmdButton)
		cmdButton->setButtonImage(image);

	cmdButton = findNonConstCommandButton( "Command_TransportExit" );
	if(cmdButton)
		cmdButton->setButtonImage(image);

	cmdButton = findNonConstCommandButton( "Command_BunkerExit" );
	if(cmdButton)
		cmdButton->setButtonImage(image);

	cmdButton = findNonConstCommandButton( "Command_FireBaseExit" );
	if(cmdButton)
		cmdButton->setButtonImage(image);

}

void ControlBar::updateUpDownImages( const Image *toggleButtonUpIn, const Image *toggleButtonUpOn, const Image *toggleButtonUpPushed,
																		 const Image *toggleButtonDownIn, const Image *toggleButtonDownOn, const Image *toggleButtonDownPushed,
																		 const Image *generalButtonEnable, const Image *generalButtonHighlight  )
{
	m_toggleButtonUpIn = toggleButtonUpIn;
	m_toggleButtonUpOn = toggleButtonUpOn;
	m_toggleButtonUpPushed = toggleButtonUpPushed;
	m_toggleButtonDownIn = toggleButtonDownIn;
	m_toggleButtonDownOn = toggleButtonDownOn;
	m_toggleButtonDownPushed = toggleButtonDownPushed;


	m_generalButtonEnable = generalButtonEnable;
	m_generalButtonHighlight = generalButtonHighlight;

	setUpDownImages();
}

void ControlBar::setUpDownImages()
{
	GameWindow *win= TheWindowManager->winGetWindowFromId( nullptr, TheNameKeyGenerator->nameToKey( "ControlBar.wnd:ButtonLarge" ) );
	if(!win)
		return;
	// we only care if it's in it's low state, else we put the default images up
	if(m_currentControlBarStage == CONTROL_BAR_STAGE_LOW)
	{
		GadgetButtonSetEnabledImage(win, m_toggleButtonUpOn);
		GadgetButtonSetHiliteImage(win, m_toggleButtonUpIn);
		GadgetButtonSetHiliteSelectedImage(win, m_toggleButtonUpPushed);
		return;
	}

	GadgetButtonSetEnabledImage(win, m_toggleButtonDownOn);
	GadgetButtonSetHiliteImage(win, m_toggleButtonDownIn);
	GadgetButtonSetHiliteSelectedImage(win, m_toggleButtonDownPushed);

}

void ControlBar::getForegroundMarkerPos(Int *x, Int *y)
{
	*x = m_controlBarForegroundMarkerPos.x;
	*y = m_controlBarForegroundMarkerPos.y;
}
void ControlBar::getBackgroundMarkerPos(Int *x, Int *y)
{
	*x = m_controlBarBackgroundMarkerPos.x;
	*y = m_controlBarBackgroundMarkerPos.y;
}

void ControlBar::drawTransitionHandler()
{
//	if(m_transitionHandler)
//		m_transitionHandler->draw();
}
enum{
	RADAR_ATTACK_GLOW_FRAMES = 150,
	RADAR_ATTACK_GLOW_NUM_TIMES = 15  ///< number of times we'll flash
};

void ControlBar::triggerRadarAttackGlow()
{
	if(!m_radarAttackGlowWindow)
		return;
	m_radarAttackGlowOn = TRUE;
	m_remainingRadarAttackGlowFrames = RADAR_ATTACK_GLOW_FRAMES;
	if(BitIsSet(m_radarAttackGlowWindow->winGetStatus(),WIN_STATUS_ENABLED) == TRUE)
		m_radarAttackGlowWindow->winEnable(FALSE);
}

void ControlBar::updateRadarAttackGlow ()
{
	if(!m_radarAttackGlowOn || !m_radarAttackGlowWindow)
		return;
	m_remainingRadarAttackGlowFrames--;
	if(m_remainingRadarAttackGlowFrames <= 0)
	{
		m_radarAttackGlowOn = FALSE;
		m_radarAttackGlowWindow->winEnable(TRUE);
		return;
	}

	if(m_remainingRadarAttackGlowFrames % RADAR_ATTACK_GLOW_NUM_TIMES == 0)
	{
		m_radarAttackGlowWindow->winEnable(!BitIsSet(m_radarAttackGlowWindow->winGetStatus(),WIN_STATUS_ENABLED));
	}


}
void ControlBar::initSpecialPowershortcutBar( Player *player)
{
	// Reborn: Clear all references to the old layout before its windows can be destroyed.
	resetSpecialPowerShortcutButtonAnimations();
	if (m_animateWindowManagerForGenShortcuts) m_animateWindowManagerForGenShortcuts->reset();
	Int i = 0;
	for( ; i < MAX_SPECIAL_POWER_SHORTCUTS; ++i )
	{
		m_specialPowerShortcutButtonParents[i] = nullptr;
		m_specialPowerShortcutButtons[i] = nullptr;
	}

	// Reborn: Drop tooltip references before destroying the previous watched player's shortcut windows.
	if (m_specialPowerLayout && m_buildToolTipLayout) deleteBuildTooltipLayout();
	if(m_specialPowerLayout)
	{
		m_specialPowerLayout->destroyWindows();
		deleteInstance(m_specialPowerLayout);
		m_specialPowerLayout = nullptr;
	}
	m_specialPowerShortcutParent = nullptr;
	m_currentlyUsedSpecialPowersButtons = 0;
	// Reborn: Clearing the watched player destroys the old layout without dereferencing a null player.
	const PlayerTemplate *pt = player ? player->getPlayerTemplate() : nullptr;

	if(!player || !pt || (!m_isObserverCommandBar && !player->isLocalPlayer()) ||
			pt->getSpecialPowerShortcutButtonCount() == 0 ||
			pt->getSpecialPowerShortcutWinName().isEmpty() ||
			!player->isPlayerActive())
		return;
	m_currentlyUsedSpecialPowersButtons = pt->getSpecialPowerShortcutButtonCount();
	AsciiString layoutName, tempName, windowName, parentName;
	layoutName = pt->getSpecialPowerShortcutWinName();
	m_specialPowerLayout = TheWindowManager->winCreateLayout(layoutName);
	m_specialPowerLayout->hide(TRUE);

	tempName = layoutName;
	tempName.concat(":GenPowersShortcutBarParent");
	NameKeyType id = TheNameKeyGenerator->nameToKey( tempName );
	m_specialPowerShortcutParent = TheWindowManager->winGetWindowFromId( nullptr, id );//m_scienceLayout->getFirstWindow();

	tempName = layoutName;
	tempName.concat(":ButtonCommand%d");
	parentName = layoutName;
	parentName.concat(":ButtonParent%d");
	m_currentlyUsedSpecialPowersButtons = std::min<Int>(MAX_SPECIAL_POWER_SHORTCUTS, pt->getSpecialPowerShortcutButtonCount());
	for( i = 0; i < MAX_SPECIAL_POWER_SHORTCUTS; i++ )
	{
		windowName.format( tempName, i+1 );
		id = TheNameKeyGenerator->nameToKey( windowName.str() );
		m_specialPowerShortcutButtons[ i ] =
			TheWindowManager->winGetWindowFromId( m_specialPowerShortcutParent, id );

		if (m_specialPowerShortcutButtons[ i ] != nullptr)
		{
			m_specialPowerShortcutButtons[ i ]->winSetStatus( WIN_STATUS_USE_OVERLAY_STATES );
			// Oh god... this is a total hack for shortcut buttons to handle rendering text top left corner...
			m_specialPowerShortcutButtons[ i ]->winSetStatus( WIN_STATUS_SHORTCUT_BUTTON );

			windowName.format( parentName, i+1 );
			id = TheNameKeyGenerator->nameToKey( windowName.str() );
			m_specialPowerShortcutButtonParents[ i ] =
				TheWindowManager->winGetWindowFromId( m_specialPowerShortcutParent, id );
		}
	}

}

void ControlBar::populateSpecialPowerShortcut( Player *player)
{
	const CommandSet *commandSet;
	Int i;
	if(!player || !player->getPlayerTemplate() ||
			player != getCurrentlyViewedPlayer() || m_currentlyUsedSpecialPowersButtons == 0 ||
			!m_specialPowerShortcutParent ||
			m_specialPowerShortcutButtons == nullptr || m_specialPowerShortcutButtonParents == nullptr)
		return;
	// Reborn: Populate the watched player's sources and sciences through the same path as the playing user.
	// Reborn: Compare commands, not compacted slot numbers, so existing shortcuts do not replay their entry on UI refresh.
	const CommandButton *previousCommands[MAX_SPECIAL_POWER_SHORTCUTS] = {};
	const Bool barWasVisible = m_specialPowerShortcutParent && !m_specialPowerShortcutParent->winIsHidden();
	for (Int slot = 0; slot < MAX_SPECIAL_POWER_SHORTCUTS; ++slot)
		if (m_specialPowerShortcutButtons[slot] && !m_specialPowerShortcutButtons[slot]->winIsHidden())
			previousCommands[slot] = (const CommandButton *)GadgetButtonGetData(m_specialPowerShortcutButtons[slot]);
	for( i = 0; i < MAX_SPECIAL_POWER_SHORTCUTS; ++i )
	{
		if (m_specialPowerShortcutButtons[i])
			m_specialPowerShortcutButtons[i]->winHide(TRUE);
		if (m_specialPowerShortcutButtonParents[i])
			m_specialPowerShortcutButtonParents[i]->winHide(TRUE);

	}

	// get command set
	if(player->getPlayerTemplate()->getSpecialPowerShortcutCommandSet().isEmpty() )
		return;
	commandSet = findCommandSet(player->getPlayerTemplate()->getSpecialPowerShortcutCommandSet()); // TEMP WILL CHANGE TO PROPER WAY ONCE WORKING
	if(!commandSet)
		return;
	// populate the button with commands defined
	Int currentButton = 0;
	const CommandButton *commandButton;
	for( i = 0; i < m_currentlyUsedSpecialPowersButtons; i++ )
	{

		// get command button
		commandButton = commandSet->getCommandButton(i);

		// if button is not present, just hide the window
		if( commandButton == nullptr )
		{
			continue;
			// hide window on interface
			//m_specialPowerShortcutButtons[ i ]->winHide( TRUE );

		}
		else
		{

			if( BitIsSet( commandButton->getOptions(), NEED_UPGRADE ) )
			{
				const UpgradeTemplate *upgrade = commandButton->getUpgradeTemplate();
				if( upgrade && !player->hasUpgradeComplete( upgrade->getUpgradeMask() ) )
				{
					//Kris: 8/13/03 - Don't show shortcut buttons that require upgrades we don't have. As far as
					//I know, only the radar van scan has this. The MOAB is handled differently (sciences).
					continue;
				}
			}

			//
			// commands that require sciences we don't have are hidden so they never show up
			// cause we can never pick "another" general technology throughout the game
			//
			if( BitIsSet( commandButton->getOptions(), NEED_SPECIAL_POWER_SCIENCE ) )
			{
				const SpecialPowerTemplate *power = commandButton->getSpecialPowerTemplate();

				if( !power )
				{
					//Should have the power.. button is probably missing the SpecialPower = xxx entry.
					DEBUG_CRASH( ("CommandButton %s needs a SpecialPower entry, but it's either incorrect or missing.", commandButton->getName().str()) );
					continue;
				}

				//We just need to find something that has the power.
				//Object *obj = player->findMostReadyShortcutSpecialPowerOfType( commandButton->getSpecialPowerTemplate()->getSpecialPowerType() );
				Object* obj = player->findMostReadyShortcutSpecialPower(commandButton->getSpecialPowerTemplate());
				if( !obj )
				{
					continue;
				}

				if( power->getRequiredScience() != SCIENCE_INVALID )
				{
					if( player->hasScience( power->getRequiredScience() ) == FALSE )
					{
						//Hide the power
						//m_specialPowerShortcutButtons[ i ]->winHide( TRUE );
						continue;
					}
					else
					{
						//The player does have the special power! Now determine if the images require
						//enhancement based on upgraded versions. This is determined by the command
						//button specifying a vector of sciences in the command button.
						Int bestIndex = -1;
						ScienceType science;
						for( size_t scienceIndex = 0; scienceIndex < commandButton->getScienceVec().size(); ++scienceIndex )
						{
							science = commandButton->getScienceVec()[ scienceIndex ];

							//Keep going until we reach the end or don't have the required science!
							if( player->hasScience( science ) )
							{
								bestIndex = scienceIndex;
							}
							else
							{
								break;
							}
						}

						if( bestIndex != -1 )
						{
							//Now get the best sciencetype.
							science = commandButton->getScienceVec()[ bestIndex ];

							const CommandSet *commandSet1;
							const CommandSet *commandSet3;
							const CommandSet *commandSet8;
							Int i;

							// get command set
							if( !player || !player->getPlayerTemplate() ||
									player->getPlayerTemplate()->getPurchaseScienceCommandSetRank1().isEmpty() ||
									player->getPlayerTemplate()->getPurchaseScienceCommandSetRank3().isEmpty() ||
									player->getPlayerTemplate()->getPurchaseScienceCommandSetRank8().isEmpty() )
							{
								continue;
							}
							commandSet1 = findCommandSet( player->getPlayerTemplate()->getPurchaseScienceCommandSetRank1() );
							commandSet3 = findCommandSet( player->getPlayerTemplate()->getPurchaseScienceCommandSetRank3() );
							commandSet8 = findCommandSet( player->getPlayerTemplate()->getPurchaseScienceCommandSetRank8() );

							if( !commandSet1 || !commandSet3 || !commandSet8 )
							{
								continue;
							}

							Bool found = FALSE;
							for( i = 0; !found && i < MAX_PURCHASE_SCIENCE_RANK_1; i++ )
							{
								const CommandButton *command = commandSet1->getCommandButton( i );
								if( command && command->getCommandType() == GUI_COMMAND_PURCHASE_SCIENCE )
								{
									//All purchase sciences specify a single science.
									if( command->getScienceVec().empty() )
									{
										DEBUG_CRASH( ("Commandbutton %s is a purchase science button without any science! Please add it.", command->getName().str() ) );
									}
									else if( command->getScienceVec()[0] == science )
									{
										commandButton->copyImagesFrom( command, TRUE );
										commandButton->copyButtonTextFrom( command, TRUE, TRUE );
										found = TRUE;
										break;
									}
								}
							}
							for( i = 0; !found && i < MAX_PURCHASE_SCIENCE_RANK_3; i++ )
							{
								const CommandButton *command = commandSet3->getCommandButton( i );
								if( command && command->getCommandType() == GUI_COMMAND_PURCHASE_SCIENCE )
								{
									//All purchase sciences specify a single science.
									if( command->getScienceVec().empty() )
									{
										DEBUG_CRASH( ("Commandbutton %s is a purchase science button without any science! Please add it.", command->getName().str() ) );
									}
									else if( command->getScienceVec()[0] == science )
									{
										commandButton->copyImagesFrom( command, TRUE );
										commandButton->copyButtonTextFrom( command, TRUE, TRUE );
										found = TRUE;
										break;
									}
								}
							}
							for( i = 0; !found && i < MAX_PURCHASE_SCIENCE_RANK_8; i++ )
							{
								const CommandButton *command = commandSet8->getCommandButton( i );
								if( command && command->getCommandType() == GUI_COMMAND_PURCHASE_SCIENCE )
								{
									//All purchase sciences specify a single science.
									if( command->getScienceVec().empty() )
									{
										DEBUG_CRASH( ("Commandbutton %s is a purchase science button without any science! Please add it.", command->getName().str() ) );
									}
									else if( command->getScienceVec()[0] == science )
									{
										commandButton->copyImagesFrom( command, TRUE );
										commandButton->copyButtonTextFrom( command, TRUE, TRUE );
										found = TRUE;
										break;
									}
								}
							}
						}
					}
				}
			}
			else if( commandButton->getCommandType() == GUI_COMMAND_SELECT_ALL_UNITS_OF_TYPE )
			{
				//Make sure we actually have an object of type that we want to be able to select.
				Object *obj = player->findAnyExistingObjectWithThingTemplate( commandButton->getThingTemplate() );
				if( !obj )
				{
					continue;
				}
			}

			DEBUG_ASSERTCRASH(m_specialPowerShortcutButtons[ currentButton ] != nullptr, ("m_specialPowerShortcutButtons[%d] is null", currentButton));
			DEBUG_ASSERTCRASH(m_specialPowerShortcutButtonParents[ currentButton ] != nullptr, ("m_specialPowerShortcutButtonParents[%d] is null", currentButton));

			// make sure the window is not hidden
			m_specialPowerShortcutButtons[ currentButton ]->winHide( FALSE );
			m_specialPowerShortcutButtonParents[ currentButton ]->winHide( FALSE );
			// enable by default
			m_specialPowerShortcutButtons[ currentButton ]->winEnable( TRUE );
			m_specialPowerShortcutButtonParents[ currentButton ]->winEnable( TRUE );

			// populate the visible button with data from the command button
			setControlCommand( m_specialPowerShortcutButtons[ currentButton ], commandButton );
			// Reborn: Initial population is read-only too, before the first availability update.
			if (m_isObserverCommandBar) m_specialPowerShortcutButtons[currentButton]->winEnable(FALSE);
			GadgetButtonSetAltSound(m_specialPowerShortcutButtons[ currentButton ], "GUIGenShortcutClick");
			currentButton++;

		}

	}
	// Reborn: Animate each new command's tray and button together, without moving or restarting existing commands.
	for (Int slot = 0; slot < MAX_SPECIAL_POWER_SHORTCUTS; ++slot)
	{
		GameWindow *button = m_specialPowerShortcutButtons[slot];
		const CommandButton *command = button && !button->winIsHidden() ?
			(const CommandButton *)GadgetButtonGetData(button) : nullptr;
		if (command && command == previousCommands[slot])
			continue; // Reborn: Preserve an entry already in progress through ordinary UI refreshes.
		if (m_shortcutButtonAnimations[slot]) m_shortcutButtonAnimations[slot]->reset();
		if (!command || !barWasVisible || !m_contextParent[CP_MASTER] || m_contextParent[CP_MASTER]->winIsHidden())
			continue;
		Bool wasPresent = FALSE;
		for (Int oldSlot = 0; oldSlot < MAX_SPECIAL_POWER_SHORTCUTS; ++oldSlot)
			if (previousCommands[oldSlot] == command) { wasPresent = TRUE; break; }
		if (!wasPresent && m_specialPowerShortcutButtonParents[slot])
		{
			if (!m_shortcutButtonAnimations[slot]) m_shortcutButtonAnimations[slot] = NEW AnimateWindowManager;
			m_shortcutButtonAnimations[slot]->registerGameWindow(m_specialPowerShortcutButtonParents[slot],
				WIN_ANIMATION_SLIDE_RIGHT, TRUE, 500, 0);
		}
	}
	if(m_contextParent[ CP_MASTER ] && !m_contextParent[ CP_MASTER ]->winIsHidden() && m_specialPowerShortcutParent->winIsHidden())
	{
		showSpecialPowerShortcut();
		animateSpecialPowerShortcut(TRUE);
	}
	updateSpecialPowerShortcut();
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Identify shortcut controls without classifying ordinary unit commands as observer powers. */
//-------------------------------------------------------------------------------------------------
Bool ControlBar::isSpecialPowerShortcutWindow(const GameWindow* window) const
{
	if (!window) return FALSE;
	for (Int i = 0; i < m_currentlyUsedSpecialPowersButtons; ++i)
		if (m_specialPowerShortcutButtons[i] == window) return TRUE;
	return FALSE;
}

//-------------------------------------------------------------------------------------------------
Bool ControlBar::hasAnyShortcutSelection() const
{
	for( Int i = 0; i < m_currentlyUsedSpecialPowersButtons; i++ )
	{
		GameWindow *win;
		const CommandButton *command;

		win = m_specialPowerShortcutButtons[ i ];
		if( win->winIsHidden() == TRUE )
			continue;

		// get the command from the control
		command = (const CommandButton *)GadgetButtonGetData(win);
		if( !command )
			continue;

		if( command->getCommandType() == GUI_COMMAND_SELECT_ALL_UNITS_OF_TYPE )
		{
			//We found one, so we'll always show shortcuts!
			return TRUE;
		}
	}
	return FALSE;
}

//-------------------------------------------------------------------------------------------------
Bool ControlBar::canShowSpecialPowerShortcut() const
{
	// Reborn: No watched player means no observer shortcut tray, including the all-player view.
	Player* player = getCurrentlyViewedPlayer();
	if (!player || !player->isPlayerActive()) return FALSE;
#ifdef RTS_GENERALS
	// Special Powers in Generals do not have the ShortcutPower flag set and therefore this function
	// is satisfied with the presence of a Command Center, which is supposed to host Special Powers.
	if (player->findNaturalCommandCenter() != nullptr)
		return true;
#endif

	if (hasAnyShortcutSelection())
		return true;

	if (player->hasAnyShortcutSpecialPower())
		return true;

	return false;
}

//-------------------------------------------------------------------------------------------------
void ControlBar::updateSpecialPowerShortcut()
{
	// Reborn: Observer and replay trays read the selected player without changing the local player.
	Player* player = getCurrentlyViewedPlayer();
	if (!player)
	{
		hideSpecialPowerShortcut();
		return;
	}
	if(!m_specialPowerShortcutParent || !m_specialPowerShortcutButtons)
		return;

	const Bool hasValidShortcutButton = canShowSpecialPowerShortcut();

	if( hasValidShortcutButton &&
		  m_specialPowerShortcutParent->winIsHidden() &&
			m_contextParent[ CP_MASTER ] &&
			!m_contextParent[ CP_MASTER ]->winIsHidden() )
	{
		showSpecialPowerShortcut();
		animateSpecialPowerShortcut(TRUE);
	}
	else if( !hasValidShortcutButton &&
					 !m_specialPowerShortcutParent->winIsHidden() &&
					 m_animateWindowManagerForGenShortcuts &&
					 m_animateWindowManagerForGenShortcuts->isFinished() )
	{
		animateSpecialPowerShortcut(FALSE);
	}

	if(m_specialPowerShortcutParent->winIsHidden())
		return;

	if(!player->isPlayerActive())
	{
		hideSpecialPowerShortcut();
		return;
	}
	if(m_contextParent[ CP_MASTER ] && !m_contextParent[ CP_MASTER ]->winIsHidden() && m_specialPowerShortcutParent->winIsHidden())
		showSpecialPowerShortcut();

	for( Int i = 0; i < m_currentlyUsedSpecialPowersButtons; i++ )
	{
		GameWindow *win;
		const CommandButton *command;
		// get the window
		win = m_specialPowerShortcutButtons[ i ];

		if( win->winIsHidden() == TRUE )
			continue;
		// get the command from the control
		command = (const CommandButton *)GadgetButtonGetData(win);
		//command = (const CommandButton *)win->winGetUserData();
		if( command == nullptr )
			continue;


		win->winClearStatus( WIN_STATUS_NOT_READY );
		win->winClearStatus( WIN_STATUS_ALWAYS_COLOR );


		// is the command available

		CommandAvailability availability = COMMAND_RESTRICTED;

		const SpecialPowerTemplate *spTemplate = command->getSpecialPowerTemplate();
		Object *obj = nullptr;
		if( spTemplate )
		{
			//obj = player->findMostReadyShortcutSpecialPowerOfType( command->getSpecialPowerTemplate()->getSpecialPowerType() );
			obj = player->findMostReadyShortcutSpecialPower(spTemplate);
			availability = getCommandAvailability( command, obj, win );
		}
		else if( command->getCommandType() == GUI_COMMAND_SELECT_ALL_UNITS_OF_TYPE )
		{
			availability = COMMAND_HIDDEN;
			Object *obj = player->findAnyExistingObjectWithThingTemplate( command->getThingTemplate() );
			if( obj )
			{
				//Make command available if it isn't a special power template shortcut power.
				availability = COMMAND_AVAILABLE;

				UnsignedInt mostReadyPercentage;
				obj = player->findMostReadyShortcutSpecialPowerForThing( command->getThingTemplate(), mostReadyPercentage );
				if( obj )
				{
					//Ugh... hacky.
					//Look for a command button for a special power and if so, then get the command availability for it.
					const CommandSet *commandSet = findCommandSet( obj->getCommandSetString() );
					if( commandSet )
					{
						for( Int commandIndex = 0; commandIndex < MAX_COMMANDS_PER_SET; commandIndex++ )
						{
							const CommandButton *evalButton = commandSet->getCommandButton( commandIndex );
							GameWindow *evalButtonWin = m_commandWindows[ commandIndex ];
							if( evalButton && evalButton->getCommandType() == GUI_COMMAND_SPECIAL_POWER )
							{
								//We want to evaluate the special powerbutton... but apply the clock overlay to our button!
								availability = getCommandAvailability( evalButton, obj, evalButtonWin, win );
								break;
							}
						}
					}
				}
			}
		}

		// enable/disable the window control
		switch( availability )
		{
			//case COMMAND_HIDDEN:
			//	win->winHide( TRUE );
			//	break;
			// Reborn: Refresh the shortcut bar when a shortcut disappears. Some objects remain
			// alive during death animations, which can otherwise leave empty shortcut slots
			// until the object is fully removed from the world.
			case COMMAND_HIDDEN:
				if (!win->winIsHidden())
				{
					win->winHide(TRUE);
					markUIDirty();
				}
				break;
			case COMMAND_RESTRICTED:
				win->winEnable( FALSE );
				break;
			case COMMAND_NOT_READY:
				win->winEnable( FALSE );
				win->winSetStatus( WIN_STATUS_NOT_READY );
				break;
			case COMMAND_CANT_AFFORD:
				win->winEnable( FALSE );
				win->winSetStatus( WIN_STATUS_ALWAYS_COLOR );
				break;
			default:
				win->winEnable( TRUE );
				break;
		}
		// Reborn: Preserve ready colors and cooldown overlays while blocking all observer shortcut activation.
		if (m_isObserverCommandBar)
		{
			win->winEnable(FALSE);
			if (availability == COMMAND_AVAILABLE || availability == COMMAND_ACTIVE)
				win->winSetStatus(WIN_STATUS_ALWAYS_COLOR);
		}
	}
}


Int ControlBar::getVisibleSpecialPowerShortcutButtonCount() const
{
	Int visibleButtons = 0;

	for (Int i = 0; i < m_currentlyUsedSpecialPowersButtons; ++i)
	{
		GameWindow* win = m_specialPowerShortcutButtons[i];
		if (win && !win->winIsHidden())
			visibleButtons++;
	}

	return visibleButtons;
}

//-------------------------------------------------------------------------------------------------
void ControlBar::drawSpecialPowerShortcutMultiplierText()
{
	// Reborn: Observer and replay trays read the selected player without changing the local player.
	Player* player = getCurrentlyViewedPlayer();
	if (!player || !m_specialPowerShortcutParent || m_specialPowerShortcutParent->winIsHidden()) return;
	for( Int i = 0; i < m_currentlyUsedSpecialPowersButtons; i++ )
	{
		GameWindow *win;
		const CommandButton *command;
		// get the window
		win = m_specialPowerShortcutButtons[ i ];

		if( win->winIsHidden() == TRUE )
			continue;
		// get the command from the control
		command = (const CommandButton *)GadgetButtonGetData(win);
		//command = (const CommandButton *)win->winGetUserData();
		if( command == nullptr )
			continue;

		//draw superweapon ready multipliers
		for( int i = 0; i < MAX_SPECIAL_POWER_SHORTCUTS; i++ )
		{
			if( !m_shortcutDisplayStrings[ i ] )
			{
				//m_shortcutDisplayStrings[ i ] = TheDisplayStringManager->newDisplayString();
				//m_shortcutDisplayStrings[ i ]->setFont( TheFontLibrary->getFont( "Arial", 16, false ) );
			}

			const SpecialPowerTemplate *spTemplate = command->getSpecialPowerTemplate();
			Int numReady = 0;
			if( spTemplate )
			{
				//numReady = player->countReadyShortcutSpecialPowersOfType( spTemplate->getSpecialPowerType() );
				numReady = player->countReadyShortcutSpecialPowers(spTemplate);
			}
			if( numReady > 1 ) // Lorenzen changed... Displaying a "1" is superfluous
			{
				UnicodeString unibuffer;
				unibuffer.format( L"%d", numReady );

				GadgetButtonSetText( win, unibuffer );

				//m_shortcutDisplayStrings[ i ]->setText( unibuffer );
				//TheControlBar->m_shortcutDisplayStrings[ i ]->draw( 600, i * 40 + 40, GameMakeColor(255,255,255,255), GameMakeColor(0,0,0,0), 0, 0 );
			}
			else
			{
				UnicodeString unibuffer;
				GadgetButtonSetText( win, unibuffer );
				//TheDisplayStringManager->freeDisplayString( m_shortcutDisplayStrings[ i ] );
				//m_shortcutDisplayStrings[ i ] = nullptr;
			}
		}
	}
}

void ControlBar::animateSpecialPowerShortcut( Bool isOn )
{
	if(!m_specialPowerShortcutParent || !m_animateWindowManagerForGenShortcuts || !m_currentlyUsedSpecialPowersButtons)
		return;
	Bool dontAnimate = TRUE;
	for( Int i = 0; i < m_currentlyUsedSpecialPowersButtons; ++i )
	{
		if (m_specialPowerShortcutButtons[i]->winGetUserData())
		{
			dontAnimate = FALSE;
			break;
		}
	}
	if(dontAnimate)
		return;

	resetSpecialPowerShortcutButtonAnimations(); // Reborn: Whole-bar transitions take ownership of motion until they finish.
	if(isOn)
	{
		m_animateWindowManagerForGenShortcuts->reset();
		m_animateWindowManagerForGenShortcuts->registerGameWindow(m_specialPowerShortcutParent,WIN_ANIMATION_SLIDE_RIGHT,TRUE,500,0);
	}
	else
	{
		m_animateWindowManagerForGenShortcuts->reverseAnimateWindow();
	}
}

void ControlBar::showSpecialPowerShortcut()
{
	// Reborn: Observer and replay trays read the selected player without changing the local player.
	Player* player = getCurrentlyViewedPlayer();
	if(TheScriptEngine->isGameEnding() || !m_specialPowerShortcutParent ||
		!m_specialPowerShortcutButtons || !player)
		return;
	Bool dontAnimate = TRUE;
	for( Int i = 0; i < m_currentlyUsedSpecialPowersButtons; ++i )
	{
		if (m_specialPowerShortcutButtons[i]->winGetUserData())
		{
			dontAnimate = FALSE;
			break;
		}
	}
	if( dontAnimate || !canShowSpecialPowerShortcut() )
		return;
	m_specialPowerShortcutParent->winHide(FALSE);
	populateSpecialPowerShortcut(player);

}

void ControlBar::hideSpecialPowerShortcut()
{
	resetSpecialPowerShortcutButtonAnimations(); // Reborn: Never leave a hidden tray at an intermediate animation position.
	if(!m_specialPowerShortcutParent)
		return;

	m_specialPowerShortcutParent->winHide(TRUE);

}

//-------------------------------------------------------------------------------------------------
/** Reborn: Clear per-button motion while the shortcut windows are still alive. */
//-------------------------------------------------------------------------------------------------
void ControlBar::resetSpecialPowerShortcutButtonAnimations()
{
	for (Int i = 0; i < MAX_SPECIAL_POWER_SHORTCUTS; ++i)
		if (m_shortcutButtonAnimations[i]) m_shortcutButtonAnimations[i]->reset();
}

void ControlBar::setFullViewportHeight()
{
	TheTacticalView->setHeight(TheDisplay->getHeight());
}

void ControlBar::setScaledViewportHeight()
{
	// Reborn: ControlBarPro is an overlay designed for a full-height tactical viewport.
	TheTacticalView->setHeight(TheDisplay->getHeight() * (UseCustomControlBar() ? 1.0f : TheGlobalData->m_viewportHeightScale));
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Apply the selected fixed bar to live windows while preserving command/input bindings. */
//-------------------------------------------------------------------------------------------------
void ControlBar::refreshCustomAppearance()
{
	if (!TheWindowManager || !m_contextParent[CP_MASTER]) return;
	// Reborn: Scheme initialization opens the bar; retain menu visibility, bar stage and hidden viewport size.
	const Bool wasHidden = m_contextParent[CP_MASTER]->winIsHidden();
	const ControlBarStages previousStage = m_currentControlBarStage;
	const Int previousViewportHeight = TheTacticalView->getHeight();
	// Reborn: reset() restores cached OLD rest positions; clear animations BEFORE applying the new layout.
	if (m_animateWindowManager) m_animateWindowManager->reset();
	if (m_animateWindowManagerForGenShortcuts) m_animateWindowManagerForGenShortcuts->reset();
	resetSpecialPowerShortcutButtonAnimations(); // Reborn: Restore tray positions before changing HUD geometry.
	if (m_generalsScreenAnimate) m_generalsScreenAnimate->reset();
	// Reborn: Finish science fades before their cached positions can overwrite the new layout.
	if (TheTransitionHandler) TheTransitionHandler->remove("GenExpFade", TRUE);
	// Reborn: Restore fixed positions first, then let the selected scheme own dynamic HUD images.
	ApplyCustomControlBarAppearance();
	// Reborn: Scheme::init restores the default stage; cache the NEW origin before it can restore the old one.
	m_contextParent[CP_MASTER]->winGetPosition(&m_defaultControlBarPosition.x, &m_defaultControlBarPosition.y);
	delete m_controlBarSchemeManager;
	m_controlBarSchemeManager = NEW ControlBarSchemeManager;
	m_controlBarSchemeManager->init();
	// Reborn: Observers keep the observer shell while watching another faction; never select that faction's player bar.
	Player* player = ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
	if (m_isObserverCommandBar)
		m_controlBarSchemeManager->setControlBarSchemeByPlayerTemplate(
			ThePlayerTemplateStore->findPlayerTemplate(NAMEKEY("FactionObserver")));
	else if (player)
		m_controlBarSchemeManager->setControlBarSchemeByPlayer(player);
	// Reborn: The observer parent spans separated panels; its empty gaps must not intercept world input.
	GameWindow* center = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("ControlBar.wnd:CenterBackground"));
	if (center)
	{
		const Bool observerSkin = UseCustomControlBar() && m_isObserverCommandBar;
		center->winSetInputFunc(observerSkin ? GameWinDefaultInput : GameWinBlockInput);
		if (observerSkin) center->winSetStatus(WIN_STATUS_SEE_THRU);
	}
	// Reborn: Hide both the money label and its invisible tooltip/click target in observer mode.
	for (const char* name : {"ControlBar.wnd:MoneyDisplay", "ControlBar.wnd:MoneyDisplayInput"})
	{
		GameWindow* money = TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey(name));
		if (money) money->winHide(m_isObserverCommandBar);
	}
	{
		// Reborn: Hide absent custom-observer widgets, and restore them when switching back to the original bar.
		for (const char* name : {"ControlBar.wnd:ButtonLarge", "ControlBar.wnd:WinUAttack"})
		{
			GameWindow* control = TheWindowManager->winGetWindowFromId(nullptr, TheNameKeyGenerator->nameToKey(name));
			if (control) control->winHide(UseCustomControlBar() && m_isObserverCommandBar);
		}
	}
	if (m_isObserverCommandBar)
	{
		// Reborn: A selected observer player enables the read-only science viewer.
		GameWindow* scienceButton = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("ControlBar.wnd:ButtonGeneral"));
		if (scienceButton)
		{
			scienceButton->winHide(FALSE);
			scienceButton->winEnable(getObserverLookAtPlayer() != nullptr);
		}
		// Reborn: Recreate the watched faction's shortcut layout when switching HUD skins or entering observer mode.
		initSpecialPowershortcutBar(getCurrentlyViewedPlayer());
		populateSpecialPowerShortcut(getCurrentlyViewedPlayer());
		// Reborn: Reinstall dynamic player names/cameos after static draw records, without resetting the watched player.
		populateObserverList();
		populateObserverInfoWindow();
	}
	// Reborn: Scheme initialization reinstalls the observer default; restore the watched faction and live contents.
	if (m_isObserverCommandBar)
	{
		applyObserverScienceTheme(m_contextParent[CP_PURCHASE_SCIENCE], getObserverLookAtPlayer());
		if (m_contextParent[CP_PURCHASE_SCIENCE] && !m_contextParent[CP_PURCHASE_SCIENCE]->winIsHidden())
			showPurchaseScience();
	}
	GameWindow* marker = TheWindowManager->winGetWindowFromId(nullptr, NAMEKEY("ControlBar.wnd:BackgroundMarker"));
	if (marker)
	{
		marker->winGetScreenPosition(&m_controlBarForegroundMarkerPos.x, &m_controlBarForegroundMarkerPos.y);
		m_controlBarBackgroundMarkerPos = m_controlBarForegroundMarkerPos;
	}
	if (m_buildToolTipLayout) m_buildToolTipLayout->hide(TRUE);
	// Reborn: Changing skins must not reveal a menu-hidden bar or expand a minimized in-game bar.
	switchControlBarStage(previousStage);
	m_contextParent[CP_MASTER]->winHide(wasHidden);
	if (wasHidden) TheTacticalView->setHeight(previousViewportHeight);
	markUIDirty();
}

//-------------------------------------------------------------------------------------------------
/** Reborn: Find the visible label of a public power without maintaining a retail-only list of template names. */
//-------------------------------------------------------------------------------------------------
AsciiString ControlBar::getSpecialPowerTextLabel(const SpecialPowerTemplate* power) const
{
	if (!power) return AsciiString();
	for (const CommandButton* command = m_commandButtons; command; command = command->getNext())
	{
		const SpecialPowerTemplate* candidate = command->getSpecialPowerTemplate();
		const GUICommandType type = command->getCommandType();
		if (candidate && candidate->getName() == power->getName() && command->getTextLabel().isNotEmpty() &&
			(type == GUI_COMMAND_SPECIAL_POWER || type == GUI_COMMAND_SPECIAL_POWER_FROM_SHORTCUT ||
			 type == GUI_COMMAND_SPECIAL_POWER_CONSTRUCT || type == GUI_COMMAND_SPECIAL_POWER_CONSTRUCT_FROM_SHORTCUT))
			return command->getTextLabel();
	}
	return AsciiString();
}
