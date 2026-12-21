#include <cstddef>
#include <cstdint>

#include "Physics.h"
#include "Utils.h"

namespace
{
void addStaticBox(b2World& world, sf::Vector2f center, sf::Vector2f half)
{
    b2BodyDef bd;
    bd.position = toWorld(center);
    b2Body* body = world.CreateBody(&bd);

    b2PolygonShape shape;
    shape.SetAsBox(half.x / SCALE, half.y / SCALE);
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.friction = 0.8f;
    body->CreateFixture(&fd);
}
}

void makeTerrain(b2World& world, const std::vector<sf::Vector2f>& terrain)
{
    b2BodyDef groundDef;
    b2Body* ground = world.CreateBody(&groundDef);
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
}

void makeWalls(b2World& world)
{
    addStaticBox(world, {RIGHT_WALL_X + 10.f, GROUND_TOP - 400.f}, {10.f, 1000.f});
    addStaticBox(world, {LEFT_WALL_X - 10.f, GROUND_TOP - 400.f}, {10.f, 1000.f});
}

void makeBlock(b2World& world, Entity& e, sf::Vector2f center, sf::Vector2f half, float angleRad,
               Material material)
{
    const MaterialSpec& spec = materialSpec(material);

    e.kind = Kind::Block;
    e.material = material;
    e.half = half;
    e.hp = e.maxHp = spec.hp;

    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position = toWorld(center);
    bd.angle = angleRad;
    bd.userData.pointer = reinterpret_cast<std::uintptr_t>(&e);
    e.body = world.CreateBody(&bd);

    b2PolygonShape shape;
    shape.SetAsBox(half.x / SCALE, half.y / SCALE);
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.density = spec.density;
    fd.friction = spec.friction;
    fd.restitution = spec.restitution;
    e.body->CreateFixture(&fd);
}

void makePig(b2World& world, Entity& e, sf::Vector2f center)
{
    e.kind = Kind::Pig;
    e.hp = e.maxHp = PIG_HP;

    b2BodyDef bd;
    bd.type = b2_dynamicBody;
    bd.position = toWorld(center);
    bd.userData.pointer = reinterpret_cast<std::uintptr_t>(&e);
    e.body = world.CreateBody(&bd);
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
}
