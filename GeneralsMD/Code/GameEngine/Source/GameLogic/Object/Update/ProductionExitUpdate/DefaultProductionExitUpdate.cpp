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

// FILE: DefaultProductionExitUpdate.cpp /////////////////////////////////////////////////////////////////////////
// Author: Graham Smallwood, January, 2002
// Desc:		Hand off produced Units to me so I can Exit them into the world with my specific style
//					This instance simply spits the guy out at a point.
///////////////////////////////////////////////////////////////////////////////////////////////////

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/RandomValue.h"
#include "Common/ThingTemplate.h"
#include "Common/Xfer.h"
#include "GameLogic/AI.h"
#include "GameLogic/AIPathfind.h"
#include "GameLogic/Locomotor.h" // Reborn: Optional low flight through the Command Center door.
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/DefaultProductionExitUpdate.h"
#include "GameLogic/Object.h"
// Reborn: Check nearby idle drones and their construction tasks before clearing the exit.
#include "GameLogic/PartitionManager.h"
#include "GameLogic/Module/DozerAIUpdate.h"

// Reborn: Share the compact target spacing between parking and busy-door bypasses.
static constexpr Real constructionDroneExitSpacing = 15.0f;

//-------------------------------------------------------------------------------------------------
/** Reborn: Clear the Command Center door without interrupting active construction drones. */
//-------------------------------------------------------------------------------------------------
static Bool clearConstructionDroneExit(Object* drone, const Coord3D& door, const Coord3D& forward)
{
	// Reborn: Leave a small tolerance for aircraft grid rounding.
	const Real spacing = constructionDroneExitSpacing;
	const Real minSeparation = spacing - 0.25f * PATHFIND_CELL_SIZE_F;
	std::vector<Object*> blockers;
	std::vector<Coord3D> occupied;
	{
		// Reborn: Finish the spatial query before issuing orders that may start another query.
		ObjectIterator* iter = ThePartitionManager->iterateObjectsInRange(&door, 5.0f * spacing, FROM_CENTER_2D);
		MemoryPoolObjectHolder hold(iter);
		for (Object* other = iter->first(); other; other = iter->next())
		{
			if (other == drone || other->getTemplate() != drone->getTemplate() || other->isEffectivelyDead() ||
				other->isOffMap() || other->getContainedBy() || drone->getRelationship(other) != ALLIES)
				continue;
			const Coord3D& pos = *other->getPosition();
			occupied.push_back(pos);
			if (sqr(pos.x - door.x) + sqr(pos.y - door.y) < sqr(minSeparation))
				blockers.push_back(other);
		}
	}

	Bool clear = true;
	for (Object* other : blockers)
	{
		AIUpdateInterface* ai = other->getAIUpdateInterface();
		DozerAIInterface* dozer = ai ? ai->getDozerAIInterface() : nullptr;
		if (!dozer || !other->isMobile() || !ai->isIdle() || ai->isMoving() || ai->isBusy() ||
			dozer->getCurrentTask() != DOZER_TASK_INVALID || dozer->isAnyTaskPending() ||
			other->testStatus(OBJECT_STATUS_IS_USING_ABILITY))
		{
			clear = false;
			continue;
		}

		// Reborn: Fill the nearest rows beside and ahead of the door before spreading farther out.
		static const ICoord2D slots[] = {
			{0, 1}, {0, -1}, {1, 0}, {1, 1}, {1, -1},
			{2, 0}, {0, 2}, {0, -2}, {2, 1}, {2, -1}, {1, 2}, {1, -2},
			{2, 2}, {2, -2}, {3, 0}, {0, 3}, {0, -3}, {3, 1}, {3, -1}, {1, 3}, {1, -3}
		};
		Bool moved = false;
		for (const ICoord2D& slot : slots)
		{
			Coord3D spot = door;
			spot.x += spacing * (slot.x * forward.x - slot.y * forward.y);
			spot.y += spacing * (slot.x * forward.y + slot.y * forward.x);
			if (!TheAI->pathfinder()->adjustDestination(other, ai->getLocomotorSet(), &spot))
				continue;
			const Real dx = spot.x - door.x;
			const Real dy = spot.y - door.y;
			if (dx * forward.x + dy * forward.y < -PATHFIND_CELL_SIZE_F ||
				dx * dx + dy * dy < sqr(minSeparation) || dx * dx + dy * dy > sqr(4.0f * spacing))
				continue;
			Bool freeSpot = true;
			for (const Coord3D& pos : occupied)
			{
				if (sqr(spot.x - pos.x) + sqr(spot.y - pos.y) < sqr(minSeparation))
				{
					freeSpot = false;
					break;
				}
			}
			if (!freeSpot)
				continue;
			ai->aiMoveToPosition(&spot, CMD_FROM_AI);
			occupied.push_back(spot);
			moved = true;
			break;
		}
		if (!moved)
			clear = false;
	}
	return clear;
}

//-------------------------------------------------------------------------------------------------
DefaultProductionExitUpdate::DefaultProductionExitUpdate( Thing *thing, const ModuleData* moduleData ) : UpdateModule( thing, moduleData )
{
	// no rally point has been set
	m_rallyPointExists = false;
	m_rallyPoint.zero();
	setWakeFrame(getObject(), UPDATE_SLEEP_FOREVER);
}

//-------------------------------------------------------------------------------------------------
DefaultProductionExitUpdate::~DefaultProductionExitUpdate()
{
}

//-------------------------------------------------------------------------------------------------
void DefaultProductionExitUpdate::exitObjectViaDoor( Object *newObj, ExitDoorType exitDoor )
{
	DEBUG_ASSERTCRASH(exitDoor == DOOR_1, ("multiple exit doors not supported here"));

	const DefaultProductionExitUpdateModuleData* data = getDefaultProductionExitUpdateModuleData();
	Object* creationObject = getObject();

	if (newObj && creationObject && data->m_specialObject.isNotEmpty())
	{
		const ThingTemplate* newTemplate = newObj->getTemplate();
		if (newTemplate && newTemplate->getName() == data->m_specialObject)
		{
			Coord3D spawnPos = *creationObject->getPosition();

			Real angle = creationObject->getOrientation();
			Real sinAngle = sin(angle);
			Real cosAngle = cos(angle);

			spawnPos.x += cosAngle * data->m_specialSpawnForwardOffset;
			spawnPos.y += sinAngle * data->m_specialSpawnForwardOffset;

			spawnPos.x += -sinAngle * data->m_specialSpawnLateralOffset;
			spawnPos.y += cosAngle * data->m_specialSpawnLateralOffset;

			spawnPos.z = TheTerrainLogic->getLayerHeight(spawnPos.x, spawnPos.y, creationObject->getLayer());

			newObj->setPosition(&spawnPos);

			Real finalAngle = angle;
			if (data->m_specialObjectSpawnsRotated)
			{
				Real randomTurn = (GameLogicRandomValue(0, 1) == 0) ? 1.57079632679f : -1.57079632679f;
				finalAngle += randomTurn;
			}

			newObj->setOrientation(finalAngle);
			newObj->setLayer(creationObject->getLayer());

			TheAI->pathfinder()->addObjectToPathfindMap(newObj);

			if (data->m_specialObjectUsesCustomRallyPoint)
			{
				const Coord3D* rallyPoint = getRallyPoint();
				if (rallyPoint)
				{
					AIUpdateInterface* ai = newObj->getAIUpdateInterface();
					if (ai)
					{
						std::vector<Coord3D> exitPath;
						exitPath.push_back(*rallyPoint);
						ai->aiFollowExitProductionPath(&exitPath, creationObject, CMD_FROM_AI);
					}
				}
			}

			return;
		}
	}


	//Object *creationObject = getObject();
	if (creationObject)
	{
		const DefaultProductionExitUpdateModuleData* md = getDefaultProductionExitUpdateModuleData();

		Real exitAngle = creationObject->getOrientation();
		const Matrix3D *transform = creationObject->getTransformMatrix();
		Vector3 loc;
		Coord3D createPoint;

		//
		// calculate the position to create the object at, we take the coord specified
		// in INI which is in model space, rotate it to match the building angle
		// and translate for building location via a transform call
		//
		loc.Set( md->m_unitCreatePoint.x, md->m_unitCreatePoint.y, md->m_unitCreatePoint.z );
		transform->Transform_Vector( *transform, loc, &loc );

		// make sure the point is on the terrain
		loc.Z = TheTerrainLogic ? TheTerrainLogic->getLayerHeight( loc.X, loc.Y, creationObject->getLayer() ) : 0.0f;

		// we need it in Coord3D form
		createPoint.x = loc.X;
		createPoint.y = loc.Y;
		createPoint.z = loc.Z;

		newObj->setPosition( &createPoint );
		newObj->setOrientation( exitAngle );
		newObj->setLayer( creationObject->getLayer() );

		/** @todo This really should be automatically wrapped up in an activation sequence
		for objects in general */
		// tell the AI about it
		TheAI->pathfinder()->addObjectToPathfindMap( newObj );
		Coord3D tmp;
		AIUpdateInterface *ai = newObj->getAIUpdateInterface();
		Locomotor *loco = ai ? ai->getCurLocomotor() : nullptr;
		// Reborn: Fly straight through the door and leave room to climb while moving forward.
		const Bool droneExit = creationObject->isKindOf(KINDOF_COMMANDCENTER) && loco && loco->beginLowFactoryExit();
		if (droneExit)
		{
			getNaturalRallyPoint(tmp, false);
			const Coord3D* forward = creationObject->getUnitDirectionVector2D();
			const Real clearance = newObj->getGeometryInfo().getBoundingCircleRadius() + PATHFIND_CELL_SIZE_F;
			tmp.x += forward->x * clearance;
			tmp.y += forward->y * clearance;
		}
		else
			getNaturalRallyPoint(tmp);

		std::vector<Coord3D> exitPath;
		exitPath.push_back(tmp);

		// Reborn: Keep the door waypoint separate from the aircraft's final destination.
		if (droneExit)
		{
			const Coord3D forward = *creationObject->getUnitDirectionVector2D();
			const Bool doorClear = clearConstructionDroneExit(newObj, tmp, forward);
			if (m_rallyPointExists || !doorClear)
			{
				if (m_rallyPointExists)
					tmp = m_rallyPoint;
				else
				{
					// Reborn: Bypass a busy drone without cancelling its task.
					const Real spacing = constructionDroneExitSpacing;
					tmp.x += forward.x * spacing;
					tmp.y += forward.y * spacing;
				}
				// Reborn: The exit state adjusts this point after clearing the door.
				exitPath.push_back(tmp);
			}
		}
		else if (m_rallyPointExists)
		{
			tmp = m_rallyPoint;
			if (ai && ai->isDoingGroundMovement())
			{
				if (TheAI->pathfinder()->adjustDestination(newObj, ai->getLocomotorSet(), &tmp))
					exitPath.push_back(tmp);

			}
		}
		if (ai) {
			ai->aiFollowExitProductionPath( &exitPath, creationObject, CMD_FROM_AI );
		}
	}

}



Bool DefaultProductionExitUpdate::getExitPosition( Coord3D& exitPosition ) const
{
	const Object *obj = getObject();
	if (!obj)
		return FALSE;

	const Matrix3D *transform = obj->getTransformMatrix();

	const DefaultProductionExitUpdateModuleData *md = getDefaultProductionExitUpdateModuleData();

	Vector3 loc;
	loc.Set( md->m_unitCreatePoint.x, md->m_unitCreatePoint.y, md->m_unitCreatePoint.z );
	transform->Transform_Vector( *transform, loc, &loc );

	exitPosition.x = loc.X;
	exitPosition.y = loc.Y;
	exitPosition.z = loc.Z;

	return TRUE;

}

//-------------------------------------------------------------------------------------------------
Bool DefaultProductionExitUpdate::getNaturalRallyPoint( Coord3D& rallyPoint, Bool offset ) const
{
	const DefaultProductionExitUpdateModuleData *data = getDefaultProductionExitUpdateModuleData();
	Vector3 p;

	//
	// get the natural rally point from the INI definition, this coord is in model space relative
	// to the model (0,0,0)
	//
	p.X = data->m_naturalRallyPoint.x;
	p.Y = data->m_naturalRallyPoint.y;
	p.Z = data->m_naturalRallyPoint.z;

	if ( offset )
	{
		Vector3 offset = p;
		offset.Normalize();
		offset *= (2*PATHFIND_CELL_SIZE_F);
		p+=offset;
	}

	// transform the point into world space
	const Matrix3D *transform = getObject()->getTransformMatrix();
	transform->Transform_Vector( *transform, p, &p );

	rallyPoint.x = p.X; rallyPoint.y = p.Y; rallyPoint.z = p.Z;
	return TRUE;
}

// ------------------------------------------------------------------------------------------------
/** CRC */
// ------------------------------------------------------------------------------------------------
void DefaultProductionExitUpdate::crc( Xfer *xfer )
{

	// extend base class
	UpdateModule::crc( xfer );

}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void DefaultProductionExitUpdate::xfer( Xfer *xfer )
{

	// version
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );

	// extend base class
	UpdateModule::xfer( xfer );

	// rally point
	xfer->xferCoord3D( &m_rallyPoint );

	// rally point exists
	xfer->xferBool( &m_rallyPointExists );

}

// ------------------------------------------------------------------------------------------------
/** Load post process */
// ------------------------------------------------------------------------------------------------
void DefaultProductionExitUpdate::loadPostProcess()
{

	// extend base class
	UpdateModule::loadPostProcess();

}
