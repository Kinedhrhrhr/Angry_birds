#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>

#include "Game.h"
#include "Utils.h"

Game::Game()
    : window(sf::VideoMode({static_cast<unsigned>(WIDTH), static_cast<unsigned>(HEIGHT)}),
             "Angry Birds Lite"),
      hud(font, "", 24),
      banner(font, "", 48),
      ui(font, "", 32),
      popupText(font, "", 28)
{
    window.setFramerateLimit(60);
    const char* fonts[] = {"C:/Windows/Fonts/arial.ttf", "C:/Windows/Fonts/segoeui.ttf",
                           "C:/Windows/Fonts/tahoma.ttf", "C:/Windows/Fonts/verdana.ttf"};
    for (const char* path : fonts)
    {
        if (font.openFromFile(path))
        {
            hasFont = true;
            break;
        }
    }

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

    loadTextures();
    resetLevel();
}

void Game::loadTextures()
{
    std::vector<std::string> names = {"bird_red", "bird_yellow", "bird_black", "bird_bigred", "bird_white", "egg", "pig"};
    for (const char* base : {"block_wood", "block_stone", "block_glass", "block_tnt"})
    {
        names.push_back(base);
        for (int i = 1; i <= 3; ++i)
            names.push_back(std::string(base) + "_" + std::to_string(i));
    }

    for (const std::string& name : names)
    {
        sf::Texture texture;
        if (texture.loadFromFile("assets/" + name + ".png"))
        {
            texture.setSmooth(true);
            textures.emplace(name, std::move(texture));
        }
    }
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
    feathers.clear();
    paused = false;
    queue = levelRoster(level);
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

    blocksValue = 0;
    buildLevel();
    dragPos = slingPos;

    const int pigsValue = pigsAlive * 5000;
    starScore[0] = pigsValue;
    starScore[1] = pigsValue + blocksValue * 2 / 5 + BIRD_BONUS;
    starScore[2] = pigsValue + blocksValue * 7 / 10 + 2 * BIRD_BONUS;
}

void Game::addStatic(sf::Vector2f center, sf::Vector2f half)
{
    b2BodyDef bd;
    bd.position = toWorld(center);
    b2Body* body = world->CreateBody(&bd);

    b2PolygonShape shape;
    shape.SetAsBox(half.x / SCALE, half.y / SCALE);
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.friction = 0.8f;
    body->CreateFixture(&fd);
}

void Game::addBox(sf::Vector2f center, sf::Vector2f half, Material material)
{
    const MaterialSpec& spec = materialSpec(material);

    entities.emplace_back();
    Entity& e = entities.back();
    e.kind = Kind::Block;
    e.material = material;
    e.half = half;
    e.hp = e.maxHp = spec.hp;
    blocksValue += 500;

    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position = toWorld(center);
    bd.userData.pointer = reinterpret_cast<std::uintptr_t>(&e);
    e.body = world->CreateBody(&bd);

    b2PolygonShape shape;
    shape.SetAsBox(half.x / SCALE, half.y / SCALE);
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.density = spec.density;
    fd.friction = spec.friction;
    fd.restitution = spec.restitution;
    e.body->CreateFixture(&fd);
}

void Game::addPig(sf::Vector2f center)
{
    entities.emplace_back();
    Entity& e = entities.back();
    e.kind = Kind::Pig;
    e.hp = e.maxHp = PIG_HP;

    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position = toWorld(center);
    bd.userData.pointer = reinterpret_cast<std::uintptr_t>(&e);
    e.body = world->CreateBody(&bd);
    e.body->SetAngularDamping(5.f);
    e.body->SetLinearDamping(0.5f);

    b2CircleShape shape;
    shape.m_radius = PIG_R / SCALE;
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.density = 1.f;
    fd.friction = 0.9f;
    fd.restitution = 0.1f;
    e.body->CreateFixture(&fd);

    ++pigsAlive;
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

        const int value = (e.kind == Kind::Pig) ? 5000 : 500;
        score += value;
        if (e.kind == Kind::Pig)
            --pigsAlive;
        popups.push_back({toScreen(e.body->GetPosition()), value, 0.f});
        world->DestroyBody(e.body);
        e.body = nullptr;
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
    if (won)
        score += birdsLeft * BIRD_BONUS;
}

void Game::update(float dt)
{
    levelTime += dt;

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
    removeDestroyed();

    for (Feather& f : feathers)
    {
        f.t += dt;
        f.vel.y += 500.f * dt;
        f.vel *= 1.f - 1.5f * dt;
        f.pos += f.vel * dt;
        f.angle += f.spin * dt;
    }
    feathers.erase(std::remove_if(feathers.begin(), feathers.end(),
                                  [](const Feather& f) { return f.t > FEATHER_TIME; }),
                   feathers.end());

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
    {
        resultStars = starCount();
        bestStars[level] = std::max(bestStars[level], resultStars);
    }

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
}
