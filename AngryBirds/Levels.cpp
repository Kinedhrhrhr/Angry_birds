#include <initializer_list>
#include <utility>
#include <vector>

#include "Game.h"
#include "Utils.h"

void Game::buildLevel()
{
    addStatic({WORLD_W / 2.f, GROUND_TOP + 20.f}, {WORLD_W / 2.f + 400.f, 20.f});
    addStatic({WORLD_W + 10.f, GROUND_TOP - 400.f}, {10.f, 1000.f});

    const float g = GROUND_TOP;

    auto box = [&](float x, float y, float hx, float hy, Material m) { addBox({x, y}, {hx, hy}, m); };
    auto pig = [&](float x, float y) { addPig({x, y}); };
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
        house(880.f, 1, Material::Wood, Material::Glass, {0}, false);
        house(1080.f, 1, Material::Wood, Material::Wood, {0}, true);
        house(1280.f, 1, Material::Stone, Material::Wood, {0}, false);
        break;
    }
    case 3:
    {
        pigOn(900.f, stack(900.f, 3, 20.f, Material::Wood));
        tnt(960.f, g - 20.f);

        house(1120.f, 1, Material::Stone, Material::Wood, {0}, false);
        tnt(1090.f, g - 120.f);
        pigOn(1150.f, g - 100.f);

        pigOn(1300.f, stack(1300.f, 2, 20.f, Material::Glass));
        break;
    }
    case 4:
    {
        pigOn(1000.f, stack(1000.f, 4, 20.f, Material::Stone));
        tnt(1060.f, g - 20.f);
        house(1190.f, 1, Material::Wood, Material::Glass, {0}, true);
        pigOn(1360.f, stack(1360.f, 2, 20.f, Material::Stone));
        pigOn(1470.f, g);
        break;
    }
    case 5:
    {
        stack(900.f, 3, 20.f, Material::Stone);
        stack(1100.f, 3, 20.f, Material::Stone);
        box(1000.f, g - 130.f, 120.f, 10.f, Material::Wood);
        tnt(950.f, g - 20.f);
        tnt(1050.f, g - 20.f);
        pigOn(1000.f, g);
        pigOn(960.f, g - 140.f);
        pigOn(1040.f, g - 140.f);
        house(1300.f, 1, Material::Stone, Material::Stone, {0}, true);
        break;
    }
    case 6:
    {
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
        house(950.f, 3, Material::Wood, Material::Glass, {0, 2}, true);
        tnt(1050.f, g - 20.f);
        house(1150.f, 2, Material::Stone, Material::Wood, {0, 1}, true);
        break;
    }
    case 8:
    {
        pigOn(950.f, stack(950.f, 5, 20.f, Material::Stone));
        tnt(1030.f, g - 20.f);
        tnt(1030.f, g - 60.f);
        house(1180.f, 3, Material::Stone, Material::Wood, {0, 1, 2}, true);
        pigOn(1340.f, stack(1340.f, 3, 20.f, Material::Glass));
        pigOn(1460.f, g);
        break;
    }
    default:
    {
        house(900.f, 3, Material::Stone, Material::Wood, {0, 1}, true);
        tnt(1000.f, g - 20.f);
        tnt(1000.f, g - 60.f);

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
