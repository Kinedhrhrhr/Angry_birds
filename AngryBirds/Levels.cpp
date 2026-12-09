#include <cstddef>
#include <initializer_list>
#include <utility>
#include <vector>

#include "Game.h"
#include "Utils.h"

namespace
{
struct Plateau
{
    float x0;
    float x1;
    float y;
};

struct TerrainSpec
{
    float slingX;
    float slingBase;
    std::vector<Plateau> plateaus;
};

TerrainSpec terrainFor(int level)
{
    switch (level)
    {
    case 0:
        return {320.f, 620.f, {{-400.f, 450.f, 620.f}, {600.f, 720.f, 510.f}, {880.f, 2800.f, 620.f}}};
    case 1:
        return {320.f, 620.f, {{-400.f, 450.f, 620.f}, {750.f, 900.f, 470.f}, {1150.f, 2800.f, 620.f}}};
    case 2:
        return {320.f,
                620.f,
                {{-400.f, 450.f, 620.f},
                 {620.f, 760.f, 480.f},
                 {900.f, 1290.f, 620.f},
                 {1370.f, 1500.f, 530.f},
                 {1570.f, 2800.f, 640.f}}};
    case 3:
        return {300.f,
                500.f,
                {{-400.f, 430.f, 500.f},
                 {800.f, 1000.f, 660.f},
                 {1300.f, 1700.f, 620.f},
                 {1760.f, 2800.f, 540.f}}};
    case 4:
        return {320.f,
                620.f,
                {{-400.f, 450.f, 620.f},
                 {800.f, 900.f, 480.f},
                 {1380.f, 1535.f, 520.f},
                 {1585.f, 1720.f, 640.f},
                 {1760.f, 2800.f, 620.f}}};
    case 5:
        return {300.f,
                520.f,
                {{-400.f, 400.f, 520.f},
                 {800.f, 950.f, 660.f},
                 {1400.f, 1760.f, 620.f},
                 {1820.f, 2800.f, 500.f}}};
    case 6:
        return {320.f,
                600.f,
                {{-400.f, 420.f, 600.f},
                 {750.f, 850.f, 440.f},
                 {1000.f, 1100.f, 560.f},
                 {1380.f, 2000.f, 620.f},
                 {2100.f, 2800.f, 560.f}}};
    case 7:
        return {300.f,
                560.f,
                {{-400.f, 420.f, 560.f},
                 {700.f, 820.f, 430.f},
                 {1000.f, 1120.f, 610.f},
                 {1500.f, 1900.f, 620.f},
                 {2000.f, 2800.f, 540.f}}};
    case 8:
        return {320.f,
                620.f,
                {{-400.f, 450.f, 620.f},
                 {650.f, 760.f, 450.f},
                 {900.f, 1000.f, 620.f},
                 {1480.f, 1680.f, 560.f},
                 {1730.f, 2800.f, 640.f}}};
    default:
        return {260.f,
                480.f,
                {{-400.f, 360.f, 480.f},
                 {700.f, 800.f, 600.f},
                 {1000.f, 1100.f, 430.f},
                 {1450.f, 1700.f, 620.f},
                 {1740.f, 2800.f, 560.f}}};
    }
}
}

void Game::buildLevel()
{
    const TerrainSpec ts = terrainFor(level);
    slingGround = ts.slingBase;
    slingPos = {ts.slingX, ts.slingBase - 120.f};

    terrain.clear();
    terrain.push_back({LEFT_WALL_X - 400.f, ts.plateaus.front().y});
    for (const Plateau& p : ts.plateaus)
    {
        terrain.push_back({p.x0, p.y});
        terrain.push_back({p.x1, p.y});
    }
    terrain.push_back({RIGHT_WALL_X + 400.f, ts.plateaus.back().y});

    b2BodyDef groundDef;
    b2Body* ground = world->CreateBody(&groundDef);
    for (std::size_t i = 0; i + 1 < terrain.size(); ++i)
    {
        const sf::Vector2f a = terrain[i];
        const sf::Vector2f b = terrain[i + 1];
        const b2Vec2 v[4] = {toWorld(a), toWorld(b), toWorld({b.x, 1500.f}), toWorld({a.x, 1500.f})};
        b2PolygonShape shape;
        shape.Set(v, 4);
        b2FixtureDef fd;
        fd.shape = &shape;
        fd.friction = 0.8f;
        ground->CreateFixture(&fd);
    }

    addStatic({RIGHT_WALL_X + 10.f, GROUND_TOP - 400.f}, {10.f, 1000.f});
    addStatic({LEFT_WALL_X - 10.f, GROUND_TOP - 400.f}, {10.f, 1000.f});

    float g = GROUND_TOP;
    const float shift = levelShift(level);

    auto box = [&](float x, float y, float hx, float hy, Material m)
    { addBox({x + shift, y}, {hx, hy}, m); };
    auto pig = [&](float x, float y) { addPig({x + shift, y}); };
    auto tnt = [&](float x, float y) { box(x, y, 20.f, 20.f, Material::Tnt); };

    auto stack = [&](float x, int n, float half, Material m)
    {
        for (int i = 0; i < n; ++i)
            box(x, g - half * static_cast<float>(2 * i + 1), half, half, m);
        return g - 2.f * half * static_cast<float>(n);
    };

    auto house = [&](float x, int floors, Material legs, Material roof,
                     std::initializer_list<int> pigFloors, bool topPig)
    {
        for (int f = 0; f < floors; ++f)
        {
            const float base = 100.f * static_cast<float>(f);
            box(x - 40.f, g - 40.f - base, 10.f, 40.f, legs);
            box(x + 40.f, g - 40.f - base, 10.f, 40.f, legs);
            box(x, g - 90.f - base, 60.f, 10.f, roof);
        }
        for (int f : pigFloors)
            pig(x, g - 100.f * static_cast<float>(f) - PIG_R - 1.f);
        if (topPig)
            pig(x, g - 100.f * static_cast<float>(floors) - PIG_R - 1.f);
    };

    auto pyramid = [&](float cx, int baseCount, const std::vector<Material>& mats,
                       const std::vector<std::pair<int, int>>& tnts)
    {
        for (int row = 0; row < static_cast<int>(mats.size()); ++row)
        {
            const int count = baseCount - 2 * row;
            for (int i = 0; i < count; ++i)
            {
                Material m = mats[static_cast<std::size_t>(row)];
                for (const auto& t : tnts)
                {
                    if (t.first == row && t.second == i)
                        m = Material::Tnt;
                }
                const float x = cx + (static_cast<float>(i) - static_cast<float>(count - 1) / 2.f) * 50.f;
                box(x, g - 25.f - 50.f * static_cast<float>(row), 25.f, 25.f, m);
            }
        }
    };

    auto pigOn = [&](float x, float topY) { pig(x, topY - PIG_R - 1.f); };

    switch (level)
    {
    case 0:
    {
        g = 620.f;
        house(900.f, 1, Material::Wood, Material::Wood, {0}, false);

        box(1080.f, g - 20.f, 20.f, 20.f, Material::Stone);
        box(1080.f, g - 60.f, 20.f, 20.f, Material::Wood);
        pigOn(1080.f, g - 80.f);

        box(1250.f, g - 40.f, 10.f, 40.f, Material::Wood);
        pigOn(1300.f, g);
        break;
    }
    case 1:
    {
        g = 620.f;
        const float cx = 1100.f;
        pyramid(cx, 7, {Material::Stone, Material::Wood, Material::Wood, Material::Glass}, {});
        pigOn(cx - 150.f, g - 50.f);
        pigOn(cx + 100.f, g - 100.f);
        pigOn(cx - 50.f, g - 150.f);
        pigOn(cx, g - 200.f);
        pigOn(cx + 215.f, g);
        break;
    }
    case 2:
    {
        g = 620.f;
        house(880.f, 1, Material::Wood, Material::Glass, {0}, false);
        g = 530.f;
        house(1080.f, 1, Material::Wood, Material::Wood, {0}, true);
        g = 640.f;
        house(1280.f, 1, Material::Stone, Material::Wood, {0}, false);
        break;
    }
    case 3:
    {
        g = 620.f;
        pigOn(900.f, stack(900.f, 3, 20.f, Material::Wood));
        tnt(960.f, g - 20.f);

        house(1120.f, 1, Material::Stone, Material::Wood, {0}, false);
        tnt(1090.f, g - 120.f);
        pigOn(1150.f, g - 100.f);

        g = 540.f;
        pigOn(1300.f, stack(1300.f, 2, 20.f, Material::Glass));
        break;
    }
    case 4:
    {
        g = 520.f;
        pigOn(1000.f, stack(1000.f, 4, 20.f, Material::Stone));
        tnt(1060.f, g - 20.f);
        g = 640.f;
        house(1190.f, 1, Material::Wood, Material::Glass, {0}, true);
        g = 620.f;
        pigOn(1360.f, stack(1360.f, 2, 20.f, Material::Stone));
        pigOn(1470.f, g);
        break;
    }
    case 5:
    {
        g = 620.f;
        stack(900.f, 3, 20.f, Material::Stone);
        stack(1100.f, 3, 20.f, Material::Stone);
        box(1000.f, g - 130.f, 120.f, 10.f, Material::Wood);
        tnt(950.f, g - 20.f);
        tnt(1050.f, g - 20.f);
        pigOn(1000.f, g);
        pigOn(960.f, g - 140.f);
        pigOn(1040.f, g - 140.f);
        g = 500.f;
        house(1300.f, 1, Material::Stone, Material::Stone, {0}, true);
        break;
    }
    case 6:
    {
        g = 620.f;
        const float cx = 1200.f;
        pyramid(cx, 9,
                {Material::Stone, Material::Wood, Material::Wood, Material::Glass, Material::Wood},
                {{1, 3}, {2, 2}});
        pigOn(cx + 200.f, g - 50.f);
        pigOn(cx - 150.f, g - 100.f);
        pigOn(cx + 100.f, g - 150.f);
        pigOn(cx - 50.f, g - 200.f);
        pigOn(cx, g - 250.f);
        pigOn(cx - 265.f, g);
        break;
    }
    case 7:
    {
        g = 620.f;
        house(950.f, 3, Material::Wood, Material::Glass, {0, 2}, true);
        tnt(1050.f, g - 20.f);
        house(1150.f, 2, Material::Stone, Material::Wood, {0, 1}, true);
        break;
    }
    case 8:
    {
        g = 560.f;
        pigOn(950.f, stack(950.f, 5, 20.f, Material::Stone));
        tnt(1030.f, g - 20.f);
        tnt(1030.f, g - 60.f);
        g = 640.f;
        house(1180.f, 3, Material::Stone, Material::Wood, {0, 1, 2}, true);
        pigOn(1340.f, stack(1340.f, 3, 20.f, Material::Glass));
        pigOn(1460.f, g);
        break;
    }
    default:
    {
        g = 620.f;
        house(900.f, 3, Material::Stone, Material::Wood, {0, 1}, true);
        tnt(1000.f, g - 20.f);
        tnt(1000.f, g - 60.f);

        g = 560.f;
        const float cx = 1290.f;
        pyramid(cx, 7, {Material::Stone, Material::Wood, Material::Glass, Material::Wood},
                {{1, 2}});
        pigOn(cx - 150.f, g - 50.f);
        pigOn(cx + 100.f, g - 100.f);
        pigOn(cx - 50.f, g - 150.f);
        pigOn(cx, g - 200.f);
        pigOn(cx + 215.f, g);
        break;
    }
    }
}
