#pragma once
#include <SFML/Graphics.hpp>
#include <cmath>
#include <iterator>
#include <map>
#include <string>
#include <vector>

constexpr float SCALE = 40.f;
constexpr float WIDTH = 1800.f;
constexpr float HEIGHT = 720.f;
constexpr float GROUND_TOP = 620.f;
constexpr float LEFT_WALL_X = -240.f;
constexpr float RIGHT_WALL_X = 2010.f;
constexpr float GRAVITY = 10.f;
constexpr float STEP = 1.f / 60.f;

constexpr float MAX_DRAG = 100.f;
constexpr float LAUNCH_POWER = 0.24f;
constexpr float PIG_R = 25.f;

constexpr float PIG_HP = 5.f;
constexpr float BIRD_HP = 40.f;
constexpr float BIRD_DAMAGE_TAKEN = 1.f;
constexpr float LOW_HP_RATIO = 0.5f;
constexpr float MIN_IMPULSE = 1.5f;
constexpr float MIN_IMPACT_SPEED = 1.5f;
constexpr float BIRD_STAY_TIME = 1.f;
constexpr float BIRD_STILL_SPEED = 1.5f;
constexpr float BIRD_ROLL_DAMPING = 1.5f;
constexpr float BIRD_ROLL_ANGULAR_DAMPING = 2.f;
constexpr float BIRD_ROLL_LIMIT = 3.f;

constexpr float YELLOW_BOOST = 2.f;
constexpr float YELLOW_STRAIGHT_TIME = 0.9f;
constexpr float BOMB_FUSE = 1.2f;
constexpr float BOMB_RADIUS = 3.f;
constexpr float BOMB_DAMAGE = 160.f;
constexpr float BOMB_IMPULSE = 16.f;
constexpr float BLAST_TIME = 0.35f;

constexpr float GLASS_RADIUS = 1.4f;
constexpr float GLASS_DAMAGE = 30.f;
constexpr float GLASS_IMPULSE = 1.5f;
constexpr float HIT_SOUND_SPEED = 3.f;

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
constexpr float DEBRIS_TIME = 0.9f;
constexpr float DUST_TIME = 0.7f;
constexpr float WARNING_TIME = 6.f;
constexpr int FEATHER_COUNT = 14;
constexpr float HULL_ART_SIZE = 1.6f;
constexpr float GROUND_TOP_RAISE = 0.35f;
constexpr float GROUND_TOP_SCALE = 1.f;
constexpr float GROUND_FILL_SCALE = 1.f;

constexpr float MUSIC_VOLUME = 40.f;
constexpr float SFX_VOLUME = 100.f;

inline float sfxGain(const std::string& name)
{
    static const std::map<std::string, float> gains = {
        {"sfx_stretch", 1.f}, {"sfx_launch", 1.f}, {"sfx_hit", 1.f}, {"sfx_wood", 1.f},
        {"sfx_glass", 1.f},   {"sfx_stone", 1.f},  {"sfx_block", 1.f}, {"sfx_pig", 1.f},
        {"sfx_boom", 1.f},    {"sfx_win", 1.f},    {"sfx_lose", 1.f}};
    const auto it = gains.find(name);
    return it == gains.end() ? 1.f : it->second;
}

constexpr float ZOOM_HOME = 1.25f;
constexpr float ZOOM_CLOSE = 0.7f;
constexpr float ZOOM_FOLLOW = 0.8f;
constexpr float HOME_X = 885.f;
constexpr float INTRO_PIGS = 2.4f;
constexpr float INTRO_SLING = 1.8f;
constexpr float INTRO_HOME = 1.4f;
constexpr float INTRO_TIME = INTRO_PIGS + INTRO_SLING + INTRO_HOME;
constexpr float SETTLE_EXTRA = 4.f;
constexpr float CALM_SPEED = 0.25f;

inline float camGroundY(float zoom)
{
    return GROUND_TOP + 100.f - HEIGHT * zoom / 2.f;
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
        {24.f, 3.f, 0.2f, sf::Color(245, 205, 40), "bird_yellow", {2.f, 0.7f, 1.2f, 1.f, 1.f}, true, false},
        {24.f, 3.f, 0.2f, sf::Color(35, 35, 40), "bird_black", {1.2f, 1.5f, 1.5f, 1.f, 1.f}, false, false},
        {33.f, 4.5f, 0.15f, sf::Color(120, 20, 40), "bird_bigred", {1.8f, 1.6f, 2.f, 1.5f, 1.6f}, false, false},
        {27.f, 1.5f, 0.3f, sf::Color(240, 240, 240), "bird_white", {1.f, 0.8f, 0.8f, 1.f, 1.f}, false, true},
    };
    return specs[static_cast<int>(t)];
}

inline const MaterialSpec& materialSpec(Material m)
{
    static const MaterialSpec specs[] = {
        {40.f, 1.f, 0.6f, 0.1f, 1.f, sf::Color(180, 120, 35), "block_wood"},
        {80.f, 2.5f, 0.8f, 0.05f, 0.6f, sf::Color(130, 130, 140), "block_stone"},
        {18.f, 0.6f, 0.2f, 0.05f, 1.f, sf::Color(170, 220, 240, 230), "block_glass"},
        {20.f, 0.8f, 0.6f, 0.1f, 1.f, sf::Color(200, 40, 30), "block_tnt"},
    };
    return specs[static_cast<int>(m)];
}
