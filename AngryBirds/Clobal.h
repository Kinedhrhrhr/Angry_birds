#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iterator>
#include <vector>

constexpr float SCALE = 40.f;
constexpr float WIDTH = 1800.f;
constexpr float HEIGHT = 720.f;
constexpr float GROUND_TOP = 620.f;
constexpr float LEFT_WALL_X = -200.f;
constexpr float RIGHT_WALL_X = 2220.f;
constexpr float GRAVITY = 10.f;
constexpr float STEP = 1.f / 60.f;

constexpr float MAX_DRAG = 100.f;
constexpr float LAUNCH_POWER = 0.24f;
constexpr float PIG_R = 25.f;

constexpr float PIG_HP = 5.f;
constexpr float MIN_IMPULSE = 1.5f;
constexpr float MIN_IMPACT_SPEED = 1.5f;
constexpr float BIRD_STAY_TIME = 1.f;
constexpr float BIRD_STILL_SPEED = 1.5f;
constexpr float BIRD_ROLL_DAMPING = 1.5f;
constexpr float BIRD_ROLL_ANGULAR_DAMPING = 2.f;
constexpr float BIRD_ROLL_LIMIT = 3.f;

constexpr float YELLOW_BOOST = 2.f;
constexpr float BOMB_FUSE = 1.2f;
constexpr float BOMB_RADIUS = 3.f;
constexpr float BOMB_DAMAGE = 160.f;
constexpr float BOMB_IMPULSE = 16.f;
constexpr float BLAST_TIME = 0.35f;

constexpr float TNT_FUSE = 1.f;
constexpr float TNT_RADIUS = 3.2f;
constexpr float TNT_DAMAGE = 140.f;
constexpr float TNT_IMPULSE = 16.f;

constexpr int WHITE_EGGS = 1;
constexpr float WHITE_LIFT = 6.f;
constexpr float EGG_R = 9.f;
constexpr float EGG_RADIUS = 1.6f;
constexpr float EGG_DAMAGE = 70.f;
constexpr float EGG_IMPULSE = 7.f;

enum class BirdType { Red, Yellow, Black, BigRed, White };
enum class Material { Wood, Stone, Glass, Tnt };

constexpr int LEVEL_COUNT = 10;
constexpr int BIRD_BONUS = 3000;
constexpr float POPUP_TIME = 1.f;
constexpr float FEATHER_TIME = 1.3f;
constexpr int FEATHER_COUNT = 14;
constexpr float YELLOW_ART_SCALE = 0.85f;

constexpr float ZOOM_HOME = 1.2f;
constexpr float ZOOM_CLOSE = 0.7f;
constexpr float ZOOM_FOLLOW = 0.8f;
constexpr float HOME_X = 1000.f;
constexpr float INTRO_PIGS = 2.4f;
constexpr float INTRO_SLING = 1.8f;
constexpr float INTRO_HOME = 1.4f;
constexpr float INTRO_TIME = INTRO_PIGS + INTRO_SLING + INTRO_HOME;
constexpr float SETTLE_EXTRA = 4.f;
constexpr float CALM_SPEED = 0.25f;

inline float levelShift(int level)
{
    static const float shifts[LEVEL_COUNT] = {150.f, 400.f, 350.f, 500.f, 450.f,
                                              600.f, 500.f, 650.f, 600.f, 650.f};
    return shifts[level];
}

inline float camGroundY(float zoom)
{
    return GROUND_TOP + 100.f - HEIGHT * zoom / 2.f;
}

inline std::vector<BirdType> levelRoster(int level)
{
    using B = BirdType;
    switch (level)
    {
    case 0: return {B::Red, B::Yellow, B::Black};
    case 1: return {B::Red, B::Yellow, B::Yellow, B::Black, B::White};
    case 2: return {B::Red, B::Yellow, B::Yellow, B::Black};
    case 3: return {B::Red, B::Yellow, B::Black, B::White};
    case 4: return {B::Red, B::Yellow, B::Black, B::BigRed};
    case 5: return {B::Red, B::Yellow, B::Black, B::White, B::BigRed};
    case 6: return {B::Red, B::Yellow, B::Yellow, B::Black, B::White};
    default: return {B::Red, B::Yellow, B::Black, B::White, B::BigRed};
    }
}

struct BirdSpec
{
    float radius;
    float density;
    float restitution;
    sf::Color color;
    const char* texture;
    float power[5];
    bool triangle;
    bool eggShape;
};

struct MaterialSpec
{
    float hp;
    float density;
    float friction;
    float restitution;
    float damageTaken;
    sf::Color color;
    const char* texture;
};

inline std::vector<sf::Vector2f> eggOutline(float rx, float ry)
{
    std::vector<sf::Vector2f> pts;
    for (int i = 0; i < 8; ++i)
    {
        const float t = 6.2832f * static_cast<float>(i) / 8.f;
        const float s = std::sin(t);
        pts.push_back({rx * std::cos(t) * (1.f + 0.18f * s), ry * s});
    }
    return pts;
}

inline float birdHalfHeight(const BirdSpec& spec)
{
    return spec.triangle ? 0.866f * spec.radius : spec.radius;
}

inline const BirdSpec& birdSpec(BirdType t)
{
    static const BirdSpec specs[] = {
        {22.f, 2.f, 0.3f, sf::Color(210, 40, 40), "bird_red", {1.f, 1.f, 1.f, 1.f, 1.f}, false, false},
        {20.f, 3.f, 0.2f, sf::Color(245, 205, 40), "bird_yellow", {2.f, 0.7f, 1.2f, 1.f, 1.f}, true, false},
        {27.f, 3.f, 0.2f, sf::Color(35, 35, 40), "bird_black", {1.2f, 1.5f, 1.5f, 1.f, 1.f}, false, false},
        {30.f, 4.5f, 0.15f, sf::Color(170, 25, 25), "bird_bigred", {1.8f, 1.6f, 2.f, 1.5f, 1.6f}, false, false},
        {21.f, 1.5f, 0.3f, sf::Color(240, 240, 240), "bird_white", {1.f, 0.8f, 0.8f, 1.f, 1.f}, false, true},
    };
    return specs[static_cast<int>(t)];
}

inline const MaterialSpec& materialSpec(Material m)
{
    static const MaterialSpec specs[] = {
        {40.f, 1.f, 0.6f, 0.1f, 1.f, sf::Color(180, 120, 35), "block_wood"},
        {80.f, 2.5f, 0.8f, 0.05f, 0.6f, sf::Color(130, 130, 140), "block_stone"},
        {18.f, 0.6f, 0.2f, 0.05f, 1.f, sf::Color(170, 220, 240, 230), "block_glass"},
        {12.f, 0.8f, 0.6f, 0.1f, 1.f, sf::Color(200, 40, 30), "block_tnt"},
    };
    return specs[static_cast<int>(m)];
}
