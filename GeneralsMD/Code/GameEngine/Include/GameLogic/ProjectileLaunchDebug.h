#pragma once

#if defined(DEBUG_CRASHING)
#include "Common/GameState.h"
#include "Common/GlobalData.h"
#include "Common/ThingTemplate.h"
#include "GameClient/Drawable.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"

//-------------------------------------------------------------------------------------------------
/** Reborn: Describe the launcher and the model conditions used in a failed projectile position lookup. */
//-------------------------------------------------------------------------------------------------
inline AsciiString describeProjectileLauncher(const Object *launcher)
{
	const Drawable *draw = launcher->getDrawable();
	AsciiString conditions;
	if (draw)
	{
		const ModelConditionFlags& flags = draw->getModelConditionFlags();
		for (Int bit = 0; bit < flags.size(); ++bit)
		{
			const char *name = flags.getBitNameIfSet(bit);
			if (!name)
				continue;
			if (conditions.isNotEmpty())
				conditions.concat(" ");
			conditions.concat(name);
		}
	}

	AsciiString map;
	if (TheGameState)
		map = TheGameState->getPristineMapName();
	if (map.isEmpty() && TheGlobalData)
		map = TheGlobalData->m_mapName;

	const ThingTemplate *type = launcher->getTemplate();
	AsciiString description;
	description.format("Object='%s' name='%s' id=%u map='%s' frame=%u conditions='%s'",
		type ? type->getName().str() : "<none>", launcher->getName().str(), (unsigned)launcher->getID(),
		map.isEmpty() ? "<unknown>" : map.str(), TheGameLogic ? TheGameLogic->getFrame() : 0u,
		!draw ? "<no drawable>" : (conditions.isEmpty() ? "NONE" : conditions.str()));
	return description;
}
#endif
