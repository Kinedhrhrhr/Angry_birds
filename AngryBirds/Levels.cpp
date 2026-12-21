#include <cstddef>

#include "Game.h"
#include "Physics.h"
#include "Utils.h"

void Game::buildLevel()
{
    slingGround = levelData.slingGround;
    slingPos = {levelData.slingX, slingGround - 120.f};

    terrain = terrainPoints(levelData);
    makeTerrain(*world, terrain);
    makeWalls(*world);

    for (const LevelObject& o : levelData.objects)
    {
        entities.emplace_back();
        Entity& e = entities.back();
        if (o.isPig)
        {
            makePig(*world, e, o.pos);
            ++pigsAlive;
        }
        else
        {
            makeBlock(*world, e, o.pos, o.size / 2.f, o.angle * 3.14159265f / 180.f, o.material);
            blocksValue += 500;
        }
    }
}
