#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "Game.h"
#include "Utils.h"

void Game::launchBird()
{
    const sf::Vector2f pull = slingPos - dragPos;
    if (length(pull) < 12.f)
    {
        state = State::Aiming;
        dragPos = slingPos;
        return;
    }

    const BirdType type = currentBird();
    const BirdSpec& spec = birdSpec(type);

    birdEntity = Entity{};
    birdEntity.kind = Kind::Bird;
    birdEntity.bird = type;
    birdEntity.hp = birdEntity.maxHp = BIRD_HP;
    birdEntity.charges = (type == BirdType::White) ? WHITE_EGGS : 0;

    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position = toWorld(dragPos);
    bd.bullet = true;
    bd.angularDamping = 0.3f;
    bd.userData.pointer = reinterpret_cast<std::uintptr_t>(&birdEntity);
    birdBody = world->CreateBody(&bd);
    birdEntity.body = birdBody;

    b2FixtureDef fd;
    fd.filter.groupIndex = -1;
    b2CircleShape circle;
    b2PolygonShape triangle;
    b2PolygonShape eggPoly;
    const BirdHull* hull = resources.hull(type);
    b2PolygonShape hullPoly;
    if (hull)
    {
        b2Vec2 pts[8];
        int n = 0;
        for (const sf::Vector2f& p : hull->pts)
        {
            if (n < 8)
                pts[n++] = toWorld(p);
        }
        hullPoly.Set(pts, n);
        fd.shape = &hullPoly;
    }
    else if (spec.triangle)
    {
        const float r = spec.radius / SCALE;
        const b2Vec2 pts[3] = {b2Vec2(r, 0.f), b2Vec2(-0.5f * r, 0.866f * r),
                               b2Vec2(-0.5f * r, -0.866f * r)};
        triangle.Set(pts, 3);
        fd.shape = &triangle;
    }
    else if (spec.eggShape)
    {
        const std::vector<sf::Vector2f> outline = eggOutline(0.88f * spec.radius, spec.radius);
        b2Vec2 pts[8];
        for (int i = 0; i < 8; ++i)
            pts[i] = toWorld(outline[static_cast<std::size_t>(i)]);
        eggPoly.Set(pts, 8);
        fd.shape = &eggPoly;
    }
    else
    {
        circle.m_radius = spec.radius / SCALE;
        fd.shape = &circle;
    }
    fd.density = spec.density;
    fd.friction = 0.5f;
    fd.restitution = spec.restitution;
    birdBody->CreateFixture(&fd);
    birdBody->SetLinearVelocity(b2Vec2(pull.x * LAUNCH_POWER, pull.y * LAUNCH_POWER));

    --birdsLeft;
    playSound("sfx_launch");
    flightTime = 0.f;
    stillTimer = 0.f;
    state = State::Flying;
}

void Game::spawnFeathers(sf::Vector2f pos, sf::Color color, int count)
{
    std::uniform_real_distribution<float> angle(0.f, 6.2832f);
    std::uniform_real_distribution<float> speed(120.f, 380.f);
    std::uniform_real_distribution<float> spin(-8.f, 8.f);

    for (int i = 0; i < count; ++i)
    {
        const float a = angle(rng);
        const float v = speed(rng);
        sf::Color c = color;
        if (i % 3 == 0)
        {
            c = sf::Color(static_cast<std::uint8_t>((color.r + 255) / 2),
                          static_cast<std::uint8_t>((color.g + 255) / 2),
                          static_cast<std::uint8_t>((color.b + 255) / 2));
        }
        particles.push_back({Particle::Kind::Feather, pos, {std::cos(a) * v, std::sin(a) * v - 120.f},
                             angle(rng), spin(rng), 0.f, FEATHER_TIME, 8.f, c});
    }
}

void Game::spawnDebris(sf::Vector2f pos, sf::Color color, int count)
{
    std::uniform_real_distribution<float> angle(0.f, 6.2832f);
    std::uniform_real_distribution<float> speed(80.f, 320.f);
    std::uniform_real_distribution<float> spin(-12.f, 12.f);
    std::uniform_real_distribution<float> size(3.f, 6.f);

    for (int i = 0; i < count; ++i)
    {
        const float a = angle(rng);
        const float v = speed(rng);
        sf::Color c = color;
        c.a = 255;
        particles.push_back({Particle::Kind::Debris, pos, {std::cos(a) * v, std::sin(a) * v - 160.f},
                             angle(rng), spin(rng), 0.f, DEBRIS_TIME, size(rng), c});
    }
}

void Game::spawnDust(sf::Vector2f pos, sf::Color color, int count)
{
    std::uniform_real_distribution<float> angle(0.f, 6.2832f);
    std::uniform_real_distribution<float> speed(10.f, 90.f);
    std::uniform_real_distribution<float> offset(-12.f, 12.f);
    std::uniform_real_distribution<float> size(10.f, 18.f);

    for (int i = 0; i < count; ++i)
    {
        const float a = angle(rng);
        const float v = speed(rng);
        sf::Color c = color;
        c.a = 255;
        particles.push_back({Particle::Kind::Dust, pos + sf::Vector2f(offset(rng), offset(rng)),
                             {std::cos(a) * v, std::sin(a) * v}, 0.f, 0.f, 0.f, DUST_TIME, size(rng), c});
    }
}

void Game::retireBird()
{
    spawnFeathers(toScreen(birdBody->GetPosition()), birdSpec(birdEntity.bird).color, FEATHER_COUNT);
    world->DestroyBody(birdBody);
    birdBody = nullptr;
    birdEntity.body = nullptr;
    settleTimer = 2.f;
    state = State::Settling;
}

void Game::useAbility()
{
    if (!birdBody)
        return;

    if (birdEntity.bird == BirdType::White)
    {
        if (birdEntity.charges > 0)
        {
            --birdEntity.charges;
            dropEgg();
        }
        return;
    }

    if (birdEntity.abilityUsed)
        return;

    birdEntity.abilityUsed = true;

    if (birdEntity.bird == BirdType::Yellow)
    {
        birdBody->SetLinearVelocity(YELLOW_BOOST * birdBody->GetLinearVelocity());
        birdBody->SetGravityScale(0.f);
    }
    else if (birdEntity.bird == BirdType::Black)
        detonate();
}

void Game::dropEgg()
{
    const b2Vec2 p = birdBody->GetPosition();
    const b2Vec2 v = birdBody->GetLinearVelocity();
    const float offset = (birdSpec(BirdType::White).radius + EGG_R + 2.f) / SCALE;

    eggs.emplace_back();
    Entity& e = eggs.back();
    e.kind = Kind::Egg;

    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.bullet = true;
    bd.position = p + b2Vec2(0.f, offset);
    bd.userData.pointer = reinterpret_cast<std::uintptr_t>(&e);
    e.body = world->CreateBody(&bd);

    const std::vector<sf::Vector2f> outline = eggOutline(EGG_R * 0.78f, EGG_R);
    b2Vec2 pts[8];
    for (int i = 0; i < 8; ++i)
        pts[i] = toWorld(outline[static_cast<std::size_t>(i)]);
    b2PolygonShape shape;
    shape.Set(pts, 8);
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.density = 2.f;
    fd.friction = 0.5f;
    fd.restitution = 0.1f;
    fd.filter.groupIndex = -1;
    e.body->CreateFixture(&fd);
    e.body->SetLinearVelocity(b2Vec2(v.x * 0.3f, 2.f));

    spawnFeathers(toScreen(p), birdSpec(BirdType::White).color, FEATHER_COUNT / 2);
    birdBody->SetLinearVelocity(b2Vec2(v.x, std::min(v.y, 0.f) - WHITE_LIFT));
}

void Game::detonate()
{
    explode(birdBody->GetPosition(), BOMB_RADIUS, BOMB_DAMAGE, BOMB_IMPULSE);
    retireBird();
}

void Game::updateDrag()
{
    if (state != State::Dragging)
        return;

    const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window), view);
    sf::Vector2f offset = mouse - slingPos;
    const float len = length(offset);
    if (len > MAX_DRAG)
        offset *= MAX_DRAG / len;

    dragPos = slingPos + offset;
    dragPos.y = std::min(dragPos.y, slingGround - birdBounds(currentBird()).halfH - 2.f);
}
