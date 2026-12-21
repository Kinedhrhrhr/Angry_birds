#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>
#include <deque>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "Clobal.h"
#include "Entity.h"
#include "Level.h"
#include "Resources.h"

class Game
{
public:
    Game();
    void run();

private:
    enum class Screen { Menu, Levels, Playing };
    enum class State { Intro, Aiming, Dragging, Flying, Settling, Won, Lost };
    enum class Icon { Restart, Levels, Next, Pause };

    struct BirdBounds
    {
        float left;
        float right;
        float halfH;
    };

    struct Popup
    {
        sf::Vector2f pos;
        int value;
        float t;
    };

    struct Particle
    {
        enum class Kind { Feather, Debris, Dust };
        Kind kind;
        sf::Vector2f pos;
        sf::Vector2f vel;
        float angle;
        float spin;
        float t;
        float life;
        float size;
        sf::Color color;
    };

    struct Blast
    {
        sf::Vector2f pos;
        float t;
        float radius;
    };

    void playSound(const std::string& name, const std::string& fallback = "");
    void updateAudio();
    void saveStars();
    int firstUnfinished() const;
    BirdBounds birdBounds(BirdType type);
    void startLevel(int index);
    void resetLevel();
    void buildLevel();
    void launchBird();
    void useAbility();
    void detonate();
    void applyBlast(b2Vec2 center, float radius, float damage, float impulse);
    void explode(b2Vec2 center, float radius, float damage, float impulse);
    void dropEgg();
    void retireBird();
    void spawnFeathers(sf::Vector2f pos, sf::Color color, int count);
    void spawnDebris(sf::Vector2f pos, sf::Color color, int count);
    void spawnDust(sf::Vector2f pos, sf::Color color, int count);
    void removeDestroyed();
    void destroyEntity(Entity& e);
    void finish(bool won);
    void togglePause();
    int starCount() const;
    float groundAt(float x) const;
    bool calm() const;
    float structureFocus() const;
    void cameraTarget(sf::Vector2f& center, float& zoom, float& rate) const;
    void updateCamera(float dt);
    bool nextEnabled() const;
    int birdsTotal() const;
    BirdType currentBird() const;

    void handleEvents();
    void handleClick(sf::Vector2i pixel);
    void updateDrag();
    void update(float dt);
    void render();

    bool drawSprite(const std::string& name, sf::Vector2f pos, sf::Vector2f size, float angle,
                    sf::Color tint = sf::Color::White);
    bool drawState(const std::string& base, bool hurt, sf::Vector2f pos, sf::Vector2f size,
                   float angle, sf::Color tint = sf::Color::White);
    bool drawTiled(const std::string& base, bool hurt, sf::Vector2f pos, sf::Vector2f size,
                   float angle, sf::Color tint = sf::Color::White);
    void drawThickLine(sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color);
    void drawCircle(sf::Vector2f pos, float r, sf::Color fill, float outline = 0.f);
    void drawBird(sf::Vector2f pos, float angle, BirdType type, bool flash = false,
                  bool hurt = false);
    void drawPig(const Entity& e);
    void drawBlock(const Entity& e);
    void drawEgg(const Entity& e);
    void drawBlasts();
    void drawParticles();
    void drawTrajectory();
    void drawHud();
    void drawPopups();
    void drawText(sf::Text& text, const std::string& str, sf::Vector2f center);
    void drawButton(const sf::FloatRect& rect, bool enabled = true);
    void drawIcon(Icon icon, sf::Vector2f center, bool enabled);
    void drawStar(sf::Vector2f center, float radius, bool lit);
    void drawBackground();
    void drawTerrain();
    void drawGround(const std::vector<sf::Vector2f>& pts);
    bool drawBackdrop(const std::string& name);
    void drawMenu();
    void drawLevels();
    void drawWorld();
    void drawOverlay();
    void drawEndScreen();
    void drawPauseButton();
    void drawPauseScreen();

    sf::RenderWindow window;
    Resources resources;
    sf::View view;
    sf::Vector2f camCenter{HOME_X, camGroundY(ZOOM_HOME)};
    float camZoom = ZOOM_HOME;
    float introTimer = 0.f;
    sf::Text hud;
    sf::Text banner;
    sf::Text ui;
    sf::Text popupText;

    std::unique_ptr<b2World> world;
    ContactListener listener;
    std::deque<Entity> entities;
    std::deque<Entity> eggs;
    std::vector<BirdType> queue;
    std::vector<Blast> blasts;
    std::vector<Popup> popups;
    std::vector<Particle> particles;
    std::mt19937 rng{std::random_device{}()};
    Entity birdEntity;
    b2Body* birdBody = nullptr;

    LevelData levelData;
    std::vector<std::string> levelWarnings;
    std::map<int, std::vector<std::string>> warningCache;
    Screen screen = Screen::Menu;
    State state = State::Aiming;
    int level = 0;
    int bestStars[LEVEL_COUNT] = {};
    int resultStars = 0;
    bool paused = false;
    int starScore[3] = {};
    int blocksValue = 0;
    sf::Vector2f slingPos{320.f, 500.f};
    float slingGround = GROUND_TOP;
    std::vector<sf::Vector2f> terrain;
    sf::Vector2f dragPos{320.f, 500.f};
    int birdsLeft = 0;
    int pigsAlive = 0;
    int score = 0;
    float levelTime = 0.f;
    float flightTime = 0.f;
    float settleTimer = 0.f;
    float stillTimer = 0.f;
    float hitCooldown = 0.f;
};
