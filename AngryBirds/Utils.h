#pragma once
#include <SFML/Graphics.hpp>
#include <box2d/box2d.h>

#include <cmath>

#include "Clobal.h"

inline float length(sf::Vector2f v) { return std::sqrt(v.x * v.x + v.y * v.y); }

inline b2Vec2 toWorld(sf::Vector2f p) { return b2Vec2(p.x / SCALE, p.y / SCALE); }

inline sf::Vector2f toScreen(b2Vec2 p) { return {p.x * SCALE, p.y * SCALE}; }

inline sf::Vector2f rotated(sf::Vector2f v, float a)
{
    const float c = std::cos(a), s = std::sin(a);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}
