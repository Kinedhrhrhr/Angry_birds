#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

#include "Game.h"
#include "Physics.h"
#include "Save.h"
#include "Utils.h"

namespace
{
const char* const PROGRESS_FILE = "progress.json";
}

Game::Game()
    : window(sf::VideoMode({static_cast<unsigned>(WIDTH), static_cast<unsigned>(HEIGHT)}),
             "Angry Birds"),
      hud(resources.font(), "", 24),
      banner(resources.font(), "", 48),
      ui(resources.font(), "", 32),
      popupText(resources.font(), "", 28)
{
    window.setFramerateLimit(60);

    hud.setFillColor(sf::Color::White);
    hud.setOutlineColor(sf::Color(0, 0, 0, 160));
    hud.setOutlineThickness(2.f);
    banner.setFillColor(sf::Color::White);
    banner.setOutlineColor(sf::Color::Black);
    banner.setOutlineThickness(3.f);
    ui.setFillColor(sf::Color::White);
    ui.setOutlineColor(sf::Color(0, 0, 0, 200));
    ui.setOutlineThickness(2.f);
    popupText.setOutlineThickness(3.f);

    loadProgress(PROGRESS_FILE, bestStars, LEVEL_COUNT);
    resetLevel();
}

void Game::playSound(const std::string& name, const std::string& fallback)
{
    resources.playSound(name, fallback);
}

void Game::updateAudio()
{
    resources.update();
    if (screen != Screen::Playing)
        resources.playMenuMusic();
    else if (state == State::Won || state == State::Lost)
        resources.stopMusic();
    else if (paused)
        resources.pauseMusic();
    else
        resources.resumeMusic();
}

void Game::saveStars()
{
    saveProgress(PROGRESS_FILE, bestStars, LEVEL_COUNT);
}

int Game::firstUnfinished() const
{
    for (int i = 0; i < LEVEL_COUNT; ++i)
    {
        if (bestStars[i] == 0)
            return i;
    }
    return 0;
}

Game::BirdBounds Game::birdBounds(BirdType type)
{
    if (const BirdHull* hull = resources.hull(type))
        return {hull->left, hull->right, hull->halfH};

    const BirdSpec& spec = birdSpec(type);
    return {spec.triangle ? 0.5f * spec.radius : spec.radius, spec.radius, birdHalfHeight(spec)};
}

int Game::birdsTotal() const
{
    return static_cast<int>(queue.size());
}

BirdType Game::currentBird() const
{
    return queue[std::clamp(birdsTotal() - birdsLeft, 0, birdsTotal() - 1)];
}

void Game::startLevel(int index)
{
    level = index;
    screen = Screen::Playing;
    resetLevel();
}

void Game::resetLevel()
{
    entities.clear();
    eggs.clear();
    blasts.clear();
    popups.clear();
    particles.clear();
    paused = false;

    std::string error;
    if (!loadLevel(level, levelData, error))
    {
        std::fprintf(stderr, "%s\n", error.c_str());
        levelData = fallbackLevel();
        levelWarnings = {error};
    }
    else
    {
        auto cached = warningCache.find(level);
        if (cached == warningCache.end())
        {
            cached = warningCache.emplace(level, validateLevel(levelData)).first;
            for (const std::string& w : cached->second)
                std::fprintf(stderr, "Level %d: %s\n", level + 1, w.c_str());
        }
        levelWarnings = cached->second;
    }

    queue = levelData.birds;
    if (levelData.shuffleBirds)
        std::shuffle(queue.begin(), queue.end(), rng);
    birdBody = nullptr;
    birdEntity = Entity{};
    birdEntity.kind = Kind::Bird;

    world = std::make_unique<b2World>(b2Vec2(0.f, GRAVITY));
    world->SetContactListener(&listener);
    listener.enabled = false;

    state = State::Intro;
    introTimer = 0.f;
    camCenter = {HOME_X, camGroundY(ZOOM_HOME)};
    camZoom = ZOOM_HOME;
    view.setCenter(camCenter);
    view.setSize({WIDTH * camZoom, HEIGHT * camZoom});
    birdsLeft = birdsTotal();
    resultStars = 0;
    pigsAlive = 0;
    score = 0;
    levelTime = 0.f;
    flightTime = 0.f;
    settleTimer = 0.f;
    stillTimer = 0.f;
    hitCooldown = 0.f;

    blocksValue = 0;
    buildLevel();
    dragPos = slingPos;

    const int pigsValue = pigsAlive * 5000;
    if (levelData.customStars)
    {
        for (int i = 0; i < 3; ++i)
            starScore[i] = levelData.stars[i];
    }
    else
    {
        starScore[0] = pigsValue;
        starScore[1] = pigsValue + blocksValue * 2 / 5 + BIRD_BONUS;
        starScore[2] = pigsValue + blocksValue * 7 / 10 + 2 * BIRD_BONUS;
    }

    if (screen == Screen::Playing)
        resources.playLevelMusic(level);
}

void Game::applyBlast(b2Vec2 center, float radius, float damage, float impulse)
{
    for (Entity& e : entities)
    {
        if (!e.body)
            continue;

        b2Vec2 d = e.body->GetPosition() - center;
        const float dist = d.Length();
        if (dist >= radius)
            continue;

        const float k = 1.f - dist / radius;
        if (dist > 1e-4f)
            d *= 1.f / dist;
        else
            d.Set(0.f, -1.f);

        float mult = 1.f;
        if (e.kind == Kind::Block)
            mult = materialSpec(e.material).damageTaken;

        e.hp -= damage * k * mult;
        e.body->ApplyLinearImpulseToCenter(impulse * k * d, true);
    }
}

void Game::explode(b2Vec2 center, float radius, float damage, float impulse)
{
    applyBlast(center, radius, damage, impulse);
    blasts.push_back({toScreen(center), 0.f, radius});
    playSound("sfx_boom");
}

void Game::destroyEntity(Entity& e)
{
    const bool pig = e.kind == Kind::Pig;
    const sf::Vector2f pos = toScreen(e.body->GetPosition());
    const int value = pig ? 5000 : 500;
    score += value;
    if (pig)
        --pigsAlive;
    popups.push_back({pos, value, 0.f});

    if (pig)
    {
        spawnDust(pos, sf::Color(140, 200, 90), 8);
        playSound("sfx_pig");
    }
    else
    {
        const MaterialSpec& spec = materialSpec(e.material);
        spawnDust(pos, sf::Color(210, 200, 185), 5);
        spawnDebris(pos, spec.color, 8);
        if (e.material == Material::Wood)
            playSound("sfx_wood", "sfx_block");
        else if (e.material == Material::Stone)
            playSound("sfx_stone", "sfx_block");
        else if (e.material == Material::Glass)
        {
            playSound("sfx_glass", "sfx_block");
            applyBlast(e.body->GetPosition(), GLASS_RADIUS, GLASS_DAMAGE, GLASS_IMPULSE);
        }
    }

    world->DestroyBody(e.body);
    e.body = nullptr;
}

void Game::removeDestroyed()
{
    for (Entity& e : entities)
    {
        if (!e.body || e.hp > 0.f)
            continue;

        if (e.kind == Kind::Block && e.material == Material::Tnt)
        {
            if (!e.lit)
            {
                e.lit = true;
                e.fuse = 0.f;
                continue;
            }
            if (e.fuse < TNT_FUSE)
                continue;
            explode(e.body->GetPosition(), TNT_RADIUS, TNT_DAMAGE, TNT_IMPULSE);
        }

        destroyEntity(e);
    }
}

bool Game::calm() const
{
    for (const Entity& e : entities)
    {
        if (!e.body)
            continue;
        if (e.lit || e.body->GetLinearVelocity().Length() > CALM_SPEED ||
            std::fabs(e.body->GetAngularVelocity()) > CALM_SPEED)
            return false;
    }
    for (const Entity& egg : eggs)
    {
        if (egg.body)
            return false;
    }
    return true;
}

float Game::groundAt(float x) const
{
    if (terrain.empty())
        return GROUND_TOP;
    if (x <= terrain.front().x)
        return terrain.front().y;
    for (std::size_t i = 1; i < terrain.size(); ++i)
    {
        if (x <= terrain[i].x)
        {
            const sf::Vector2f a = terrain[i - 1];
            const sf::Vector2f b = terrain[i];
            return a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x);
        }
    }
    return terrain.back().y;
}

int Game::starCount() const
{
    int stars = 0;
    for (int threshold : starScore)
    {
        if (score >= threshold)
            ++stars;
    }
    return stars;
}

void Game::togglePause()
{
    paused = !paused;
    if (paused && state == State::Dragging)
    {
        state = State::Aiming;
        dragPos = slingPos;
    }
}

bool Game::nextEnabled() const
{
    return state == State::Won && level + 1 < LEVEL_COUNT;
}

void Game::finish(bool won)
{
    state = won ? State::Won : State::Lost;
    playSound(won ? "sfx_win" : "sfx_lose");
    if (won)
    {
        score += birdsLeft * BIRD_BONUS;
        bestStars[level] = std::max(bestStars[level], starCount());
        saveStars();
    }
}

void Game::update(float dt)
{
    levelTime += dt;
    hitCooldown -= dt;

    if (state == State::Intro)
    {
        introTimer += dt;
        if (introTimer >= INTRO_TIME)
            state = State::Aiming;
    }
    listener.enabled = levelTime > 1.5f;

    for (Entity& e : entities)
    {
        if (e.lit && e.body)
            e.fuse += dt;
    }

    listener.clear();
    world->Step(dt, 8, 3);

    if (hitCooldown <= 0.f && listener.strongestImpact() > HIT_SOUND_SPEED)
    {
        playSound("sfx_hit");
        hitCooldown = 0.15f;
    }

    removeDestroyed();

    for (Particle& p : particles)
    {
        p.t += dt;
        float gravity = 500.f;
        float drag = 1.5f;
        if (p.kind == Particle::Kind::Debris)
        {
            gravity = 900.f;
            drag = 0.5f;
        }
        else if (p.kind == Particle::Kind::Dust)
        {
            gravity = -60.f;
            drag = 2.5f;
        }
        p.vel.y += gravity * dt;
        p.vel *= 1.f - drag * dt;
        p.pos += p.vel * dt;
        p.angle += p.spin * dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(),
                                   [](const Particle& p) { return p.t > p.life; }),
                    particles.end());

    for (Popup& p : popups)
        p.t += dt;
    popups.erase(std::remove_if(popups.begin(), popups.end(),
                                [](const Popup& p) { return p.t > POPUP_TIME; }),
                 popups.end());

    for (Blast& b : blasts)
        b.t += dt;
    blasts.erase(std::remove_if(blasts.begin(), blasts.end(),
                                [](const Blast& b) { return b.t > BLAST_TIME; }),
                 blasts.end());

    for (Entity& egg : eggs)
    {
        if (!egg.body)
            continue;

        const b2Vec2 p = egg.body->GetPosition();
        const bool lost = p.y * SCALE > HEIGHT + 200.f;
        if (egg.touched || lost)
        {
            if (egg.touched)
                explode(p, EGG_RADIUS, EGG_DAMAGE, EGG_IMPULSE);
            world->DestroyBody(egg.body);
            egg.body = nullptr;
        }
    }

    if (pigsAlive == 0 && state != State::Won && state != State::Lost)
        finish(true);

    if (state == State::Won)
        resultStars = starCount();

    if (state == State::Flying && birdBody && birdEntity.bird == BirdType::Black &&
        birdEntity.touched)
    {
        birdEntity.fuse += dt;
        if (birdEntity.fuse >= BOMB_FUSE)
            detonate();
    }

    if (state == State::Flying && birdBody)
    {
        flightTime += dt;

        if (birdEntity.bird == BirdType::Yellow && birdEntity.abilityUsed &&
            birdEntity.fuse < YELLOW_STRAIGHT_TIME)
        {
            birdEntity.fuse += dt;
            if (birdEntity.fuse >= YELLOW_STRAIGHT_TIME)
                birdBody->SetGravityScale(1.f);
        }

        if (birdEntity.touched)
        {
            birdEntity.touchTime += dt;
            birdBody->SetLinearDamping(BIRD_ROLL_DAMPING);
            birdBody->SetAngularDamping(BIRD_ROLL_ANGULAR_DAMPING);
        }

        const b2Vec2 p = birdBody->GetPosition();

        const bool still =
            birdBody->GetLinearVelocity().Length() < BIRD_STILL_SPEED && flightTime > 1.f;
        stillTimer = still ? stillTimer + dt : 0.f;

        const bool out = p.x * SCALE < LEFT_WALL_X - 200.f || p.x * SCALE > RIGHT_WALL_X + 200.f ||
                         p.y * SCALE > HEIGHT + 200.f;

        if (stillTimer >= BIRD_STAY_TIME || birdEntity.touchTime >= BIRD_ROLL_LIMIT || out ||
            flightTime > 20.f)
            retireBird();
    }
    else if (state == State::Settling)
    {
        settleTimer -= dt;
        if (settleTimer <= 0.f && (calm() || settleTimer < -SETTLE_EXTRA))
        {
            if (pigsAlive == 0)
                finish(true);
            else if (birdsLeft == 0)
                finish(false);
            else
            {
                dragPos = slingPos;
                state = State::Aiming;
            }
        }
    }
}

void Game::run()
{
    sf::Clock clock;
    float accumulator = 0.f;

    while (window.isOpen())
    {
        handleEvents();
        updateAudio();
        const float frame = std::min(clock.restart().asSeconds(), 0.1f);
        if (screen == Screen::Playing && !paused)
        {
            updateDrag();
            accumulator += frame;
            while (accumulator >= STEP)
            {
                update(STEP);
                accumulator -= STEP;
            }
            updateCamera(frame);
        }
        else
        {
            accumulator = 0.f;
        }
        render();
    }

    saveStars();
}
