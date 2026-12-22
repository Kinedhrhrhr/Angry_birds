#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>
#include <algorithm>
#include <cstdint>
#include <unordered_map>

#include "Global.h"

enum class Kind { Bird, Pig, Block, Egg };

struct Entity
{
    Kind kind = Kind::Block;
    Material material = Material::Wood;
    BirdType bird = BirdType::Red;
    b2Body* body = nullptr;
    sf::Vector2f half{0.f, 0.f};
    float hp = 0.f;
    float maxHp = 0.f;
    bool touched = false;
    bool abilityUsed = false;
    float fuse = 0.f;
    float touchTime = 0.f;
    int charges = 0;
    bool lit = false;
};

class ContactListener : public b2ContactListener
{
public:
    bool enabled = false;

    void clear()
    {
        impacts.clear();
        strongest = 0.f;
    }

    float strongestImpact() const { return strongest; }

    void PreSolve(b2Contact* contact, const b2Manifold*) override
    {
        if (contact->GetManifold()->pointCount == 0)
            return;

        b2WorldManifold wm;
        contact->GetWorldManifold(&wm);
        const b2Vec2 va = contact->GetFixtureA()->GetBody()->GetLinearVelocityFromWorldPoint(wm.points[0]);
        const b2Vec2 vb = contact->GetFixtureB()->GetBody()->GetLinearVelocityFromWorldPoint(wm.points[0]);
        const float speed = -b2Dot(vb - va, wm.normal);

        float& stored = impacts[contact];
        stored = std::max(stored, speed);
    }

    void PostSolve(b2Contact* contact, const b2ContactImpulse* impulse) override
    {
        if (!enabled)
            return;

        Entity* a = get(contact->GetFixtureA()->GetBody());
        Entity* b = get(contact->GetFixtureB()->GetBody());

        if (a && (a->kind == Kind::Bird || a->kind == Kind::Egg))
            a->touched = true;
        if (b && (b->kind == Kind::Bird || b->kind == Kind::Egg))
            b->touched = true;

        float force = 0.f;
        for (int i = 0; i < impulse->count; ++i)
            force += impulse->normalImpulses[i];

        if (force < MIN_IMPULSE)
            return;

        const auto it = impacts.find(contact);
        if (it == impacts.end() || it->second < MIN_IMPACT_SPEED)
            return;

        strongest = std::max(strongest, it->second);
        apply(a, b, force);
        apply(b, a, force);
    }

private:
    std::unordered_map<b2Contact*, float> impacts;
    float strongest = 0.f;

    static Entity* get(b2Body* body)
    {
        return reinterpret_cast<Entity*>(body->GetUserData().pointer);
    }

    static void apply(Entity* target, Entity* other, float force)
    {
        if (!target || target->kind == Kind::Egg)
            return;

        if (target->kind == Kind::Bird)
        {
            target->hp -= force * BIRD_DAMAGE_TAKEN;
            return;
        }

        float k = 1.f;
        int index = 4;
        if (target->kind == Kind::Block)
        {
            k = materialSpec(target->material).damageTaken;
            index = static_cast<int>(target->material);
        }
        if (other && other->kind == Kind::Bird)
            k *= birdSpec(other->bird).power[index];

        target->hp -= force * k;
    }
};
