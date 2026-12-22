#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>

#include "Game.h"
#include "Utils.h"

bool Game::drawState(const std::string& base, bool hurt, sf::Vector2f pos, sf::Vector2f size,
                     float angle, sf::Color tint)
{
    if (hurt && (drawSprite(base + "_hurt", pos, size, angle, tint) ||
                 drawSprite(base + "_3", pos, size, angle, tint)))
        return true;

    sf::Color color = tint;
    if (hurt)
    {
        color = sf::Color(static_cast<std::uint8_t>(tint.r * 0.65f), static_cast<std::uint8_t>(tint.g * 0.65f),
                          static_cast<std::uint8_t>(tint.b * 0.65f), tint.a);
    }
    return drawSprite(base, pos, size, angle, color) || drawSprite(base + "_1", pos, size, angle, color);
}

bool Game::drawTiled(const std::string& base, bool hurt, sf::Vector2f pos, sf::Vector2f size,
                     float angle, sf::Color tint)
{
    const bool horizontal = size.x >= size.y;
    const float shortSide = horizontal ? size.y : size.x;
    const float longSide = horizontal ? size.x : size.y;
    const int count = std::max(1, static_cast<int>(std::lround(longSide / shortSide)));
    const float tile = longSide / static_cast<float>(count);
    const sf::Vector2f tileSize =
        horizontal ? sf::Vector2f(tile + 0.6f, size.y) : sf::Vector2f(size.x, tile + 0.6f);

    bool drawn = false;
    for (int i = 0; i < count; ++i)
    {
        const float offset = (static_cast<float>(i) + 0.5f) * tile - longSide / 2.f;
        const sf::Vector2f local = horizontal ? sf::Vector2f(offset, 0.f) : sf::Vector2f(0.f, offset);
        if (drawState(base, hurt, pos + rotated(local, angle), tileSize, angle, tint))
            drawn = true;
    }
    return drawn;
}

bool Game::drawSprite(const std::string& name, sf::Vector2f pos, sf::Vector2f size, float angle,
                      sf::Color tint)
{
    const sf::Texture* tex = resources.texture(name);
    if (!tex)
        return false;

    const sf::Vector2f texSize(tex->getSize());
    sf::Sprite sprite(*tex);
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

void Game::drawBird(sf::Vector2f pos, float angle, BirdType type, bool flash, bool hurt)
{
    const BirdSpec& spec = birdSpec(type);
    const float r = spec.radius;
    const float k = r / 18.f;

    const sf::Color tint = flash ? sf::Color(255, 110, 110) : sf::Color::White;
    const BirdHull* hull = resources.hull(type);
    if (hull)
    {
        if (drawState(spec.texture, hurt, pos + rotated(hull->spriteOffset, angle), hull->artSize,
                      angle, tint))
            return;
    }
    else if (!spec.triangle)
    {
        const sf::Vector2f artSize =
            spec.eggShape ? sf::Vector2f(1.76f * r, 2.f * r) : sf::Vector2f(2.f * r, 2.f * r);
        if (drawState(spec.texture, hurt, pos, artSize, angle, tint))
            return;
    }

    sf::Color base = spec.color;
    if (hurt)
    {
        base = sf::Color(static_cast<std::uint8_t>(base.r * 0.7f), static_cast<std::uint8_t>(base.g * 0.7f),
                         static_cast<std::uint8_t>(base.b * 0.7f));
    }
    const sf::Color fill = flash ? sf::Color(255, 255, 255) : base;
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

    if (drawState("pig", ratio <= LOW_HP_RATIO, pos, {2.f * PIG_R, 2.f * PIG_R}, angle))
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
    const float ratio = std::clamp(e.hp / e.maxHp, 0.f, 1.f);
    const bool flash = e.lit && std::fmod(e.fuse, 0.2f) < 0.1f;
    const sf::Color tint = flash ? sf::Color(255, 90, 90) : sf::Color::White;

    const sf::Vector2f size = e.half * 2.f;
    const bool tnt = e.material == Material::Tnt;
    if (drawTiled(spec.texture, !tnt && ratio <= LOW_HP_RATIO, pos, size, angle, tint))
        return;

    const float k = 0.5f + 0.5f * (tnt ? 1.f : ratio);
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

void Game::drawParticles()
{
    for (const Particle& p : particles)
    {
        const float k = std::clamp(p.t / p.life, 0.f, 1.f);
        sf::Color c = p.color;

        if (p.kind == Particle::Kind::Feather)
        {
            c.a = static_cast<std::uint8_t>(255.f * (1.f - k));
            sf::CircleShape feather(p.size);
            feather.setOrigin({p.size, p.size});
            feather.setScale({camZoom, 0.3f * camZoom});
            feather.setPosition(p.pos);
            feather.setRotation(sf::radians(p.angle));
            feather.setFillColor(c);
            window.draw(feather);
        }
        else if (p.kind == Particle::Kind::Debris)
        {
            c.a = static_cast<std::uint8_t>(255.f * (1.f - k * k));
            sf::RectangleShape chip({p.size * 1.6f * camZoom, p.size * camZoom});
            chip.setOrigin({p.size * 0.8f * camZoom, p.size * 0.5f * camZoom});
            chip.setPosition(p.pos);
            chip.setRotation(sf::radians(p.angle));
            chip.setFillColor(c);
            chip.setOutlineColor(sf::Color(40, 30, 30, c.a));
            chip.setOutlineThickness(1.f);
            window.draw(chip);
        }
        else
        {
            c.a = static_cast<std::uint8_t>(140.f * (1.f - k));
            drawCircle(p.pos, p.size * (1.f + 1.5f * k) * camZoom, c);
        }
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
    if (!resources.hasFont())
        return;

    hud.setString("Level " + std::to_string(level + 1) + "    Birds: " + std::to_string(birdsLeft) + "    Pigs: " + std::to_string(pigsAlive) +
                  "    Score: " + std::to_string(score));
    hud.setPosition({16.f, 10.f});
    window.draw(hud);

    if (levelTime < WARNING_TIME && !levelWarnings.empty())
    {
        ui.setCharacterSize(20);
        ui.setFillColor(sf::Color(255, 220, 90));
        float y = 52.f;
        for (const std::string& w : levelWarnings)
        {
            drawText(ui, "! " + w, {WIDTH / 2.f, y});
            y += 26.f;
        }
        ui.setFillColor(sf::Color::White);
    }
}

void Game::drawPopups()
{
    if (!resources.hasFont())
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

void Game::drawGround(const std::vector<sf::Vector2f>& pts)
{
    if (pts.size() < 2)
        return;

    const sf::Texture* fillTexture = resources.texture("ground_fill");
    const sf::Texture* topTexture = resources.texture("ground_top");
    const bool fillTex = fillTexture != nullptr;
    const bool topTex = topTexture != nullptr;

    sf::VertexArray dirt(sf::PrimitiveType::TriangleStrip, pts.size() * 2);
    const sf::Color dirtColor = fillTex ? sf::Color::White : sf::Color(110, 80, 50);
    for (std::size_t i = 0; i < pts.size(); ++i)
    {
        const sf::Vector2f p = pts[i];
        dirt[i * 2].position = p;
        dirt[i * 2].color = dirtColor;
        dirt[i * 2].texCoords = p / GROUND_FILL_SCALE;
        dirt[i * 2 + 1].position = {p.x, 1500.f};
        dirt[i * 2 + 1].color = dirtColor;
        dirt[i * 2 + 1].texCoords = sf::Vector2f(p.x, 1500.f) / GROUND_FILL_SCALE;
    }
    sf::RenderStates fillStates;
    if (fillTex)
        fillStates.texture = fillTexture;
    window.draw(dirt, fillStates);

    const float textureHeight = topTex ? static_cast<float>(topTexture->getSize().y) : 8.f;
    const float thickness = topTex ? textureHeight * GROUND_TOP_SCALE : 8.f;
    const float raise = topTex ? thickness * GROUND_TOP_RAISE : 0.f;
    const sf::Color topColor = topTex ? sf::Color::White : sf::Color(95, 170, 60);

    sf::VertexArray top(sf::PrimitiveType::TriangleStrip, pts.size() * 2);
    float along = 0.f;
    for (std::size_t i = 0; i < pts.size(); ++i)
    {
        const sf::Vector2f p = pts[i];
        if (i > 0)
            along += length(p - pts[i - 1]);
        top[i * 2].position = {p.x, p.y - raise};
        top[i * 2].color = topColor;
        top[i * 2].texCoords = {along / GROUND_TOP_SCALE, 0.f};
        top[i * 2 + 1].position = {p.x, p.y - raise + thickness};
        top[i * 2 + 1].color = topColor;
        top[i * 2 + 1].texCoords = {along / GROUND_TOP_SCALE, textureHeight};
    }
    sf::RenderStates topStates;
    if (topTex)
        topStates.texture = topTexture;
    window.draw(top, topStates);
}

void Game::drawTerrain()
{
    drawGround(terrain);
}

void Game::drawBackground()
{
    drawGround({{-4000.f, GROUND_TOP}, {6000.f, GROUND_TOP}});
}

bool Game::drawBackdrop(const std::string& name)
{
    const sf::Texture* tex = resources.texture(name);
    if (!tex)
        return false;

    const sf::Vector2f texSize(tex->getSize());
    const float scale = std::max(WIDTH / texSize.x, HEIGHT / texSize.y);
    sf::Sprite sprite(*tex);
    sprite.setOrigin(texSize / 2.f);
    sprite.setScale({scale, scale});
    sprite.setPosition({WIDTH / 2.f, HEIGHT / 2.f});
    window.draw(sprite);
    return true;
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
        const BirdBounds bounds = birdBounds(queue[i]);
        const float cx = x - bounds.right;
        drawBird({cx, slingGround - bounds.halfH}, 0.f, queue[i]);
        x = cx - bounds.left - 14.f;
    }

    const sf::Vector2f leftFork{slingPos.x - 8.f, slingPos.y};
    const sf::Vector2f rightFork{slingPos.x + 8.f, slingPos.y};
    if (atSling)
    {
        const sf::Vector2f pos = (state == State::Dragging) ? dragPos : slingPos;
        const sf::Color band(60, 30, 20);
        drawThickLine(leftFork, pos, 5.f, band);
        drawThickLine(rightFork, pos, 5.f, band);
        drawBird(pos, 0.f, currentBird());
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
        drawBird(toScreen(birdBody->GetPosition()), birdBody->GetAngle(), birdEntity.bird, flash,
                 birdEntity.hp <= birdEntity.maxHp * LOW_HP_RATIO);
    }

    drawBlasts();
    drawParticles();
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
            center = {slingPos.x + 200.f, camGroundY(ZOOM_CLOSE)};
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
            center = {std::clamp(p.x, LEFT_WALL_X + WIDTH * ZOOM_FOLLOW / 2.f,
                                 RIGHT_WALL_X - WIDTH * ZOOM_FOLLOW / 2.f),
                      std::min(camGroundY(ZOOM_FOLLOW), p.y + 150.f)};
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

    const float halfWidth = WIDTH * camZoom / 2.f;
    camCenter.x = std::max(LEFT_WALL_X + halfWidth, std::min(camCenter.x, RIGHT_WALL_X - halfWidth));

    view.setCenter(camCenter);
    view.setSize({WIDTH * camZoom, HEIGHT * camZoom});
}

void Game::render()
{
    window.clear(sf::Color(135, 206, 235));

    if (screen == Screen::Playing)
    {
        if (!drawBackdrop(levelData.background))
            drawBackdrop("bg_game");
        window.setView(view);
        drawTerrain();
        drawWorld();
        window.setView(window.getDefaultView());
        drawOverlay();
    }
    else if (screen == Screen::Menu)
    {
        if (!drawBackdrop("bg_menu"))
            drawBackground();
        drawMenu();
    }
    else
    {
        drawBackdrop("bg_levels");
        drawLevels();
    }

    window.display();
}
