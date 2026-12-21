#include <cmath>
#include <cstdio>
#include <deque>
#include <fstream>
#include <nlohmann/json.hpp>

#include "Entity.h"
#include "Level.h"
#include "Physics.h"
#include "Utils.h"

namespace
{
using json = nlohmann::json;

bool birdFromName(const std::string& name, BirdType& out)
{
    if (name == "red")
        out = BirdType::Red;
    else if (name == "yellow")
        out = BirdType::Yellow;
    else if (name == "black")
        out = BirdType::Black;
    else if (name == "bigred")
        out = BirdType::BigRed;
    else if (name == "white")
        out = BirdType::White;
    else
        return false;
    return true;
}

bool materialFromName(const std::string& name, Material& out)
{
    if (name == "wood")
        out = Material::Wood;
    else if (name == "stone")
        out = Material::Stone;
    else if (name == "glass")
        out = Material::Glass;
    else if (name == "tnt")
        out = Material::Tnt;
    else
        return false;
    return true;
}

bool reachable(sf::Vector2f from, sf::Vector2f to)
{
    const float v = MAX_DRAG * LAUNCH_POWER;
    const float dx = (to.x - from.x) / SCALE;
    const float h = (from.y - to.y) / SCALE;
    if (dx <= 0.f)
        return false;
    const float v2 = v * v;
    return v2 * v2 - GRAVITY * (GRAVITY * dx * dx + 2.f * h * v2) >= 0.f;
}

std::string format(const char* text, int value)
{
    char buffer[160];
    std::snprintf(buffer, sizeof(buffer), text, value);
    return buffer;
}
}

std::string levelPath(int index)
{
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "assets/levels/level_%02d.json", index + 1);
    return buffer;
}

bool loadLevel(int index, LevelData& out, std::string& error)
{
    const std::string path = levelPath(index);
    std::ifstream file(path);
    if (!file)
    {
        error = "Level file not found: " + path;
        return false;
    }

    json j = json::parse(file, nullptr, false);
    if (j.is_discarded())
    {
        error = "Invalid JSON in " + path;
        return false;
    }

    try
    {
        LevelData data;
        data.name = j.value("name", "Level " + std::to_string(index + 1));
        data.background = j.value("background", "bg_game");
        data.shuffleBirds = j.value("shuffleBirds", true);

        const json& sling = j.at("sling");
        data.slingX = sling.at("x").get<float>();
        data.slingGround = sling.at("ground").get<float>();

        for (const json& item : j.at("birds"))
        {
            BirdType type;
            if (!birdFromName(item.get<std::string>(), type))
            {
                error = "Unknown bird in " + path;
                return false;
            }
            data.birds.push_back(type);
        }

        for (const json& item : j.at("terrain"))
            data.plateaus.push_back({item.at(0).get<float>(), item.at(1).get<float>(), item.at(2).get<float>()});

        for (const json& item : j.at("objects"))
        {
            LevelObject object;
            const std::string type = item.at("type").get<std::string>();
            object.isPig = type == "pig";
            if (!object.isPig && type != "block")
            {
                error = "Unknown object type in " + path;
                return false;
            }
            object.pos = {item.at("x").get<float>(), item.at("y").get<float>()};
            if (!object.isPig)
            {
                if (!materialFromName(item.at("material").get<std::string>(), object.material))
                {
                    error = "Unknown material in " + path;
                    return false;
                }
                object.size = {item.at("w").get<float>(), item.at("h").get<float>()};
                object.angle = item.value("angle", 0.f);
            }
            data.objects.push_back(object);
        }

        if (j.contains("stars"))
        {
            data.customStars = true;
            for (int i = 0; i < 3; ++i)
                data.stars[i] = j.at("stars").at(static_cast<std::size_t>(i)).get<int>();
        }

        if (data.plateaus.empty() || data.birds.empty())
        {
            error = "Level has no terrain or no birds: " + path;
            return false;
        }

        out = data;
        return true;
    }
    catch (const json::exception& e)
    {
        error = path + ": " + e.what();
        return false;
    }
}

LevelData fallbackLevel()
{
    LevelData data;
    data.name = "Fallback";
    data.birds = {BirdType::Red, BirdType::Red, BirdType::Red};
    data.plateaus = {{-400.f, 2800.f, GROUND_TOP}};
    LevelObject block;
    block.material = Material::Wood;
    block.pos = {1000.f, GROUND_TOP - 40.f};
    block.size = {20.f, 80.f};
    data.objects.push_back(block);
    LevelObject pig;
    pig.isPig = true;
    pig.pos = {1060.f, GROUND_TOP - PIG_R - 1.f};
    data.objects.push_back(pig);
    return data;
}

std::vector<sf::Vector2f> terrainPoints(const LevelData& data)
{
    std::vector<sf::Vector2f> pts;
    pts.push_back({LEFT_WALL_X - 400.f, data.plateaus.front().y});
    for (const Plateau& p : data.plateaus)
    {
        pts.push_back({p.x0, p.y});
        pts.push_back({p.x1, p.y});
    }
    pts.push_back({RIGHT_WALL_X + 400.f, data.plateaus.back().y});
    return pts;
}

std::vector<std::string> validateLevel(const LevelData& data)
{
    std::vector<std::string> warnings;

    int pigs = 0;
    for (const LevelObject& o : data.objects)
    {
        if (o.isPig)
            ++pigs;
    }
    if (pigs == 0)
        warnings.push_back("Level has no pigs");

    const int birds = static_cast<int>(data.birds.size());
    if (birds * 2 < pigs)
        warnings.push_back(format("Not enough birds (%d) for the number of pigs", birds));

    const sf::Vector2f sling{data.slingX, data.slingGround - 120.f};
    int unreachable = 0;
    int outside = 0;
    for (const LevelObject& o : data.objects)
    {
        if (o.pos.x < LEFT_WALL_X || o.pos.x > RIGHT_WALL_X)
            ++outside;
        if (o.isPig && !reachable(sling, o.pos))
            ++unreachable;
    }
    if (unreachable > 0)
        warnings.push_back(format("%d pig(s) out of shot range", unreachable));
    if (outside > 0)
        warnings.push_back(format("%d object(s) outside the level walls", outside));

    b2World world(b2Vec2(0.f, GRAVITY));
    ContactListener listener;
    world.SetContactListener(&listener);
    listener.enabled = true;

    makeTerrain(world, terrainPoints(data));
    makeWalls(world);

    std::deque<Entity> entities;
    std::vector<b2Vec2> start;
    for (const LevelObject& o : data.objects)
    {
        entities.emplace_back();
        Entity& e = entities.back();
        if (o.isPig)
            makePig(world, e, o.pos);
        else
            makeBlock(world, e, o.pos, o.size / 2.f, o.angle * 3.14159265f / 180.f, o.material);
        start.push_back(e.body->GetPosition());
    }

    for (int i = 0; i < 300; ++i)
    {
        listener.clear();
        world.Step(STEP, 8, 3);
    }

    int damaged = 0;
    int moved = 0;
    for (std::size_t i = 0; i < entities.size(); ++i)
    {
        const Entity& e = entities[i];
        if (e.hp < e.maxHp - 0.01f)
            ++damaged;
        const b2Vec2 d = e.body->GetPosition() - start[i];
        if (d.Length() * SCALE > 30.f)
            ++moved;
    }
    if (damaged > 0)
        warnings.push_back(format("%d object(s) damaged at rest: unstable structure", damaged));
    if (moved > 0)
        warnings.push_back(format("%d object(s) moved by themselves: unstable structure", moved));

    return warnings;
}
