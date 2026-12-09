#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include "Game.h"
#include "Utils.h"

bool Game::drawSprite(const std::string& name, sf::Vector2f pos, sf::Vector2f size, float angle,
                      sf::Color tint)
{
    const auto it = textures.find(name);
    if (it == textures.end())
        return false;

    const sf::Vector2f texSize(it->second.getSize());
    sf::Sprite sprite(it->second);
    sprite.setOrigin(texSize / 2.f);
    sprite.setScale({size.x / texSize.x, size.y / texSize.y});
    sprite.setPosition(pos);
    sprite.setRotation(sf::radians(angle));
    sprite.setColor(tint);
    window.draw(sprite);
    return true;
}

void Game::drawThickLine(sf::Vector2f a, sf::Vector2f b, float thickness, sf::Color color)
{
    const sf::Vector2f d = b - a;
    sf::RectangleShape line({length(d), thickness});
    line.setOrigin({0.f, thickness / 2.f});
    line.setPosition(a);
    line.setRotation(sf::radians(std::atan2(d.y, d.x)));
    line.setFillColor(color);
    window.draw(line);
}

void Game::drawCircle(sf::Vector2f pos, float r, sf::Color fill, float outline)
{
    sf::CircleShape c(r);
    c.setOrigin({r, r});
    c.setPosition(pos);
    c.setFillColor(fill);
    if (outline > 0.f)
    {
        c.setOutlineColor(sf::Color(40, 30, 30));
        c.setOutlineThickness(-outline);
    }
    window.draw(c);
}

void Game::drawBird(sf::Vector2f pos, float angle, BirdType type, bool flash)
{
    const BirdSpec& spec = birdSpec(type);
    const float r = spec.radius;
    const float k = r / 18.f;

    const sf::Color tint = flash ? sf::Color(255, 110, 110) : sf::Color::White;
    if (spec.triangle)
    {
        const sf::Vector2f center = pos + rotated({0.25f * r, 0.f}, angle);
        if (drawSprite(spec.texture, center,
                       {1.5f * r * YELLOW_ART_SCALE, 1.732f * r * YELLOW_ART_SCALE}, angle, tint))
            return;
    }
    else
    {
        const sf::Vector2f artSize =
            spec.eggShape ? sf::Vector2f(1.76f * r, 2.f * r) : sf::Vector2f(2.f * r, 2.f * r);
        if (drawSprite(spec.texture, pos, artSize, angle, tint))
            return;
    }

    const sf::Color fill = flash ? sf::Color(255, 255, 255) : spec.color;
    if (spec.triangle)
    {
        sf::ConvexShape tri(3);
        tri.setPoint(0, {r, 0.f});
        tri.setPoint(1, {-0.5f * r, 0.866f * r});
        tri.setPoint(2, {-0.5f * r, -0.866f * r});
        tri.setPosition(pos);
        tri.setRotation(sf::radians(angle));
        tri.setFillColor(fill);
        tri.setOutlineColor(sf::Color(40, 30, 30));
        tri.setOutlineThickness(-2.f);
        window.draw(tri);
    }
    else if (spec.eggShape)
    {
        const std::vector<sf::Vector2f> outline = eggOutline(0.88f * r, r);
        sf::ConvexShape body(outline.size());
        for (std::size_t i = 0; i < outline.size(); ++i)
            body.setPoint(i, outline[i]);
        body.setPosition(pos);
        body.setRotation(sf::radians(angle));
        body.setFillColor(fill);
        body.setOutlineColor(sf::Color(40, 30, 30));
        body.setOutlineThickness(-2.f);
        window.draw(body);
    }
    else
    {
        drawCircle(pos, r, fill, 2.f);
    }

    const sf::Vector2f beakOffset =
        spec.triangle ? sf::Vector2f(0.55f * r, 0.f)
                      : (spec.eggShape ? sf::Vector2f(0.7f * r, 3.f * k) : sf::Vector2f(r - 1.f, 4.f * k));
    const sf::Vector2f eyeOffset =
        spec.triangle ? sf::Vector2f(0.05f * r, -0.22f * r)
                      : (spec.eggShape ? sf::Vector2f(4.f * k, -5.f * k) : sf::Vector2f(5.f * k, -5.f * k));

    sf::CircleShape beak(5.f * k, 3);
    beak.setOrigin({5.f * k, 5.f * k});
    beak.setPosition(pos + rotated(beakOffset, angle));
    beak.setRotation(sf::radians(angle + 1.5708f));
    beak.setFillColor(sf::Color(250, 140, 40));
    window.draw(beak);

    const sf::Vector2f eye = pos + rotated(eyeOffset, angle);
    drawCircle(eye, 5.f * k, sf::Color::White);
    drawCircle(eye + rotated({1.5f * k, 0.f}, angle), 2.f * k, sf::Color::Black);

    if (type == BirdType::Black)
    {
        const sf::Vector2f root = pos + rotated({0.f, -r}, angle);
        const sf::Vector2f tip = pos + rotated({4.f * k, -r - 8.f * k}, angle);
        drawThickLine(root, tip, 3.f, sf::Color(200, 160, 60));
        drawCircle(tip, 3.f, sf::Color(255, 120, 30));
    }
}

void Game::drawPig(const Entity& e)
{
    const sf::Vector2f pos = toScreen(e.body->GetPosition());
    const float angle = e.body->GetAngle();

    const float ratio = std::clamp(e.hp / e.maxHp, 0.f, 1.f);

    const auto shade = static_cast<std::uint8_t>(130 + 125 * ratio);
    if (drawSprite("pig", pos, {2.f * PIG_R, 2.f * PIG_R}, angle, sf::Color(255, shade, shade)))
        return;

    const sf::Color body(static_cast<std::uint8_t>(150 - 60 * ratio),
                         static_cast<std::uint8_t>(200 - 20 * ratio), 80);
    drawCircle(pos, PIG_R, body, 2.f);

    for (float dx : {-6.f, 6.f})
    {
        const sf::Vector2f eye = pos + rotated({dx, -4.f}, angle);
        drawCircle(eye, 4.5f, sf::Color::White);
        drawCircle(eye, 2.f, sf::Color::Black);
    }
    drawCircle(pos + rotated({0.f, 7.f}, angle), 5.f, sf::Color(120, 180, 70), 1.f);
}

void Game::drawBlock(const Entity& e)
{
    const MaterialSpec& spec = materialSpec(e.material);
    const sf::Vector2f pos = toScreen(e.body->GetPosition());
    const float angle = e.body->GetAngle();
    const bool tnt = e.material == Material::Tnt;
    const float ratio = tnt ? 1.f : std::clamp(e.hp / e.maxHp, 0.f, 1.f);
    const bool flash = e.lit && std::fmod(e.fuse, 0.2f) < 0.1f;
    const sf::Color tint = flash ? sf::Color(255, 90, 90) : sf::Color::White;

    const sf::Vector2f size = e.half * 2.f;
    const int stage = ratio > 0.66f ? 0 : (ratio > 0.33f ? 1 : 2);
    for (int s = stage; s >= 0; --s)
    {
        if (drawSprite(std::string(spec.texture) + "_" + std::to_string(s + 1), pos, size, angle,
                       tint))
            return;
    }

    const auto shade = static_cast<std::uint8_t>(120 + 135 * ratio);
    const sf::Color single = flash ? sf::Color(255, 90, 90) : sf::Color(shade, shade, shade);
    if (drawSprite(spec.texture, pos, size, angle, single))
        return;

    const float k = 0.5f + 0.5f * ratio;
    sf::RectangleShape r({e.half.x * 2.f, e.half.y * 2.f});
    r.setOrigin(e.half);
    r.setPosition(pos);
    r.setRotation(sf::radians(angle));
    r.setFillColor(flash ? sf::Color(255, 255, 255)
                         : sf::Color(static_cast<std::uint8_t>(spec.color.r * k),
                                     static_cast<std::uint8_t>(spec.color.g * k),
                                     static_cast<std::uint8_t>(spec.color.b * k), spec.color.a));
    r.setOutlineColor(sf::Color(50, 40, 30));
    r.setOutlineThickness(-2.f);
    window.draw(r);
}

void Game::drawEgg(const Entity& e)
{
    const sf::Vector2f pos = toScreen(e.body->GetPosition());
    const float angle = e.body->GetAngle();

    if (drawSprite("egg", pos, {2.f * EGG_R * 0.78f, 2.f * EGG_R}, angle))
        return;

    const std::vector<sf::Vector2f> outline = eggOutline(EGG_R * 0.78f, EGG_R);
    sf::ConvexShape c(outline.size());
    for (std::size_t i = 0; i < outline.size(); ++i)
        c.setPoint(i, outline[i]);
    c.setPosition(pos);
    c.setRotation(sf::radians(angle));
    c.setFillColor(sf::Color(250, 250, 240));
    c.setOutlineColor(sf::Color(40, 30, 30));
    c.setOutlineThickness(-2.f);
    window.draw(c);
}

void Game::drawFeathers()
{
    for (const Feather& f : feathers)
    {
        const float k = std::clamp(f.t / FEATHER_TIME, 0.f, 1.f);
        sf::Color c = f.color;
        c.a = static_cast<std::uint8_t>(255.f * (1.f - k));

        sf::CircleShape feather(8.f);
        feather.setOrigin({8.f, 8.f});
        feather.setScale({camZoom, 0.3f * camZoom});
        feather.setPosition(f.pos);
        feather.setRotation(sf::radians(f.angle));
        feather.setFillColor(c);
        window.draw(feather);
    }
}

void Game::drawBlasts()
{
    for (const Blast& b : blasts)
    {
        const float k = std::clamp(b.t / BLAST_TIME, 0.f, 1.f);
        const auto alpha = static_cast<std::uint8_t>(200.f * (1.f - k));
        drawCircle(b.pos, b.radius * SCALE * k, sf::Color(255, 160, 40, alpha));
        drawCircle(b.pos, b.radius * SCALE * k * 0.6f, sf::Color(255, 240, 160, alpha));
    }
}

void Game::drawTrajectory()
{
    if (state != State::Dragging)
        return;

    const sf::Vector2f v = (slingPos - dragPos) * LAUNCH_POWER;
    for (int i = 1; i <= 14; ++i)
    {
        const float t = static_cast<float>(i) * 0.12f;
        const sf::Vector2f p = dragPos + v * (SCALE * t) +
                               sf::Vector2f(0.f, 0.5f * GRAVITY * SCALE * t * t);
        if (p.y > groundAt(p.x))
            break;
        drawCircle(p, 3.f * camZoom, sf::Color(255, 255, 255, 200));
    }
}

void Game::drawHud()
{
    if (!hasFont)
        return;

    hud.setString("Level " + std::to_string(level + 1) + "    Birds: " + std::to_string(birdsLeft) + "    Pigs: " + std::to_string(pigsAlive) +
                  "    Score: " + std::to_string(score));
    hud.setPosition({16.f, 10.f});
    window.draw(hud);
}

void Game::drawPopups()
{
    if (!hasFont)
        return;

    popupText.setScale({camZoom, camZoom});
    for (const Popup& p : popups)
    {
        const float k = std::clamp(p.t / POPUP_TIME, 0.f, 1.f);
        const auto alpha = static_cast<std::uint8_t>(255.f * (1.f - k));
        popupText.setFillColor(sf::Color(255, 230, 80, alpha));
        popupText.setOutlineColor(sf::Color(0, 0, 0, alpha));
        drawText(popupText, std::to_string(p.value), {p.pos.x, p.pos.y - 70.f * k});
    }
}

void Game::drawTerrain()
{
    if (terrain.size() < 2)
        return;

    sf::VertexArray dirt(sf::PrimitiveType::TriangleStrip, terrain.size() * 2);
    sf::VertexArray grass(sf::PrimitiveType::TriangleStrip, terrain.size() * 2);
    const sf::Color dirtColor(110, 80, 50);
    const sf::Color grassColor(95, 170, 60);

    for (std::size_t i = 0; i < terrain.size(); ++i)
    {
        const sf::Vector2f p = terrain[i];
        dirt[i * 2].position = p;
        dirt[i * 2].color = dirtColor;
        dirt[i * 2 + 1].position = {p.x, 1500.f};
        dirt[i * 2 + 1].color = dirtColor;
        grass[i * 2].position = p;
        grass[i * 2].color = grassColor;
        grass[i * 2 + 1].position = {p.x, p.y + 8.f};
        grass[i * 2 + 1].color = grassColor;
    }

    window.draw(dirt);
    window.draw(grass);
}

void Game::drawBackground()
{
    sf::RectangleShape dirt({10000.f, 3000.f});
    dirt.setPosition({-4000.f, GROUND_TOP});
    dirt.setFillColor(sf::Color(110, 80, 50));
    window.draw(dirt);
    sf::RectangleShape grass({10000.f, 8.f});
    grass.setPosition({-4000.f, GROUND_TOP});
    grass.setFillColor(sf::Color(95, 170, 60));
    window.draw(grass);
}

void Game::drawWorld()
{
    sf::RectangleShape post({12.f, slingGround - slingPos.y - 10.f});
    post.setOrigin({6.f, 0.f});
    post.setPosition({slingPos.x, slingPos.y + 10.f});
    post.setFillColor(sf::Color(90, 60, 30));
    window.draw(post);

    for (const Entity& e : entities)
    {
        if (!e.body)
            continue;
        if (e.kind == Kind::Block)
            drawBlock(e);
        else if (e.kind == Kind::Pig)
            drawPig(e);
    }

    const bool atSling =
        state == State::Intro || state == State::Aiming || state == State::Dragging;
    const int next = birdsTotal() - birdsLeft + (atSling ? 1 : 0);
    float x = slingPos.x - 50.f;
    for (int i = next; i < birdsTotal(); ++i)
    {
        const BirdSpec& waiting = birdSpec(queue[i]);
        const float leftReach = waiting.triangle ? 0.5f * waiting.radius : waiting.radius;
        const float cx = x - waiting.radius;
        drawBird({cx, slingGround - birdHalfHeight(waiting)}, 0.f, queue[i]);
        x = cx - leftReach - 14.f;
    }

    const sf::Vector2f leftFork{slingPos.x - 8.f, slingPos.y};
    const sf::Vector2f rightFork{slingPos.x + 8.f, slingPos.y};
    if (atSling)
    {
        const sf::Vector2f pos = (state == State::Dragging) ? dragPos : slingPos;
        const sf::Color band(60, 30, 20);
        drawThickLine(leftFork, pos, 5.f, band);
        drawBird(pos, 0.f, currentBird());
        drawThickLine(rightFork, pos, 5.f, band);
        drawTrajectory();
    }

    for (const Entity& egg : eggs)
    {
        if (egg.body)
            drawEgg(egg);
    }

    if (birdBody)
    {
        const bool flash = birdEntity.bird == BirdType::Black && birdEntity.touched &&
                           std::fmod(birdEntity.fuse, 0.2f) < 0.1f;
        drawBird(toScreen(birdBody->GetPosition()), birdBody->GetAngle(), birdEntity.bird, flash);
    }

    drawBlasts();
    drawFeathers();
    drawPopups();
}

void Game::drawOverlay()
{
    drawHud();

    if (paused)
        drawPauseScreen();
    else if (state == State::Won || state == State::Lost)
        drawEndScreen();
    else
        drawPauseButton();
}

float Game::structureFocus() const
{
    float lo = 1e9f;
    float hi = -1e9f;
    for (const Entity& e : entities)
    {
        if (!e.body)
            continue;
        const float x = e.body->GetPosition().x * SCALE;
        lo = std::min(lo, x);
        hi = std::max(hi, x);
    }
    return hi < lo ? 1000.f : (lo + hi) / 2.f;
}

void Game::cameraTarget(sf::Vector2f& center, float& zoom, float& rate) const
{
    const sf::Vector2f home{HOME_X, camGroundY(ZOOM_HOME)};

    switch (state)
    {
    case State::Intro:
        rate = 2.f;
        if (introTimer < INTRO_PIGS)
        {
            center = {structureFocus(), camGroundY(ZOOM_CLOSE)};
            zoom = ZOOM_CLOSE;
        }
        else if (introTimer < INTRO_PIGS + INTRO_SLING)
        {
            center = {slingPos.x + 250.f, camGroundY(ZOOM_CLOSE)};
            zoom = ZOOM_CLOSE;
        }
        else
        {
            center = home;
            zoom = ZOOM_HOME;
        }
        break;
    case State::Flying:
        if (birdBody)
        {
            const sf::Vector2f p = toScreen(birdBody->GetPosition());
            center = {std::clamp(p.x, LEFT_WALL_X - 40.f + WIDTH * ZOOM_FOLLOW / 2.f,
                                         RIGHT_WALL_X + 40.f - WIDTH * ZOOM_FOLLOW / 2.f), std::min(camGroundY(ZOOM_FOLLOW), p.y + 150.f)};
            zoom = ZOOM_FOLLOW;
            rate = 6.f;
        }
        break;
    case State::Settling:
        break;
    default:
        center = home;
        zoom = ZOOM_HOME;
        rate = 2.5f;
        break;
    }
}

void Game::updateCamera(float dt)
{
    sf::Vector2f target = camCenter;
    float zoom = camZoom;
    float rate = 2.5f;
    cameraTarget(target, zoom, rate);

    const float k = 1.f - std::exp(-rate * dt);
    camCenter += (target - camCenter) * k;
    camZoom += (zoom - camZoom) * k;

    view.setCenter(camCenter);
    view.setSize({WIDTH * camZoom, HEIGHT * camZoom});
}

void Game::render()
{
    window.clear(sf::Color(135, 206, 235));

    if (screen == Screen::Playing)
    {
        window.setView(view);
        drawTerrain();
        drawWorld();
        window.setView(window.getDefaultView());
        drawOverlay();
    }
    else if (screen == Screen::Menu)
    {
        drawBackground();
        drawMenu();
    }
    else
    {
        drawLevels();
    }

    window.display();
}
