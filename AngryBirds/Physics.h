#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>
#include <vector>

#include "Global.h"
#include "Entity.h"

void makeTerrain(b2World& world, const std::vector<sf::Vector2f>& terrain);
void makeWalls(b2World& world);
void makeBlock(b2World& world, Entity& e, sf::Vector2f center, sf::Vector2f half, float angleRad,
               Material material);
void makePig(b2World& world, Entity& e, sf::Vector2f center);
