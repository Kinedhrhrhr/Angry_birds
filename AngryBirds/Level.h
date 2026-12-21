#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "Clobal.h"

struct Plateau
{
    float x0;
    float x1;
    float y;
};

struct LevelObject
{
    bool isPig = false;
    Material material = Material::Wood;
    sf::Vector2f pos{0.f, 0.f};
    sf::Vector2f size{0.f, 0.f};
    float angle = 0.f;
};

struct LevelData
{
    std::string name = "Level";
    std::string background = "bg_game";
    float slingX = 320.f;
    float slingGround = GROUND_TOP;
    std::vector<BirdType> birds;
    bool shuffleBirds = true;
    std::vector<Plateau> plateaus;
    std::vector<LevelObject> objects;
    bool customStars = false;
    int stars[3] = {0, 0, 0};
};

std::string levelPath(int index);
bool loadLevel(int index, LevelData& out, std::string& error);
LevelData fallbackLevel();
std::vector<sf::Vector2f> terrainPoints(const LevelData& data);
std::vector<std::string> validateLevel(const LevelData& data);
