#include <algorithm>
#include <cstdint>

#include "Game.h"
#include "Utils.h"

void Game::launchBird()
{
    const sf::Vector2f pull = SLING_POS - dragPos;
    if (length(pull) < 12.f)
    {
        state = State::Aiming;
        dragPos = SLING_POS;
        return;
    }

    const BirdType type = currentBird();
    const BirdSpec& spec = birdSpec(type);

    birdEntity = Entity{};
    birdEntity.kind = Kind::Bird;
    birdEntity.bird = type;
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
    if (spec.triangle)
    {
        const float r = spec.radius / SCALE;
        const b2Vec2 pts[3] = {b2Vec2(r, 0.f), b2Vec2(-0.5f * r, 0.866f * r),
                               b2Vec2(-0.5f * r, -0.866f * r)};
        triangle.Set(pts, 3);
        fd.shape = &triangle;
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
    flightTime = 0.f;
    stillTimer = 0.f;
    state = State::Flying;
}

void Game::retireBird()
{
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
        birdBody->SetLinearVelocity(YELLOW_BOOST * birdBody->GetLinearVelocity());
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

    b2CircleShape shape;
    shape.m_radius = EGG_R / SCALE;
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.density = 2.f;
    fd.friction = 0.5f;
    fd.restitution = 0.1f;
    fd.filter.groupIndex = -1;
    e.body->CreateFixture(&fd);
    e.body->SetLinearVelocity(b2Vec2(v.x * 0.3f, 2.f));

    birdBody->SetLinearVelocity(b2Vec2(v.x, v.y - WHITE_LIFT));
}

void Game::explode(b2Vec2 center, float radius, float damage, float impulse)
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

    blasts.push_back({toScreen(center), 0.f, radius});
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
    sf::Vector2f offset = mouse - SLING_POS;
    const float len = length(offset);
    if (len > MAX_DRAG)
        offset *= MAX_DRAG / len;

    dragPos = SLING_POS + offset;
    dragPos.y = std::min(dragPos.y, GROUND_TOP - birdHalfHeight(birdSpec(currentBird())) - 2.f);
}
