#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>

#include "Game.h"
#include "Utils.h"

static sf::FloatRect menuStartRect() { return sf::FloatRect({WIDTH / 2.f - 170.f, 250.f}, {340.f, 80.f}); }

static sf::FloatRect menuLevelsRect() { return sf::FloatRect({WIDTH / 2.f - 170.f, 350.f}, {340.f, 80.f}); }

static sf::FloatRect menuExitRect() { return sf::FloatRect({WIDTH / 2.f - 170.f, 450.f}, {340.f, 80.f}); }

static sf::FloatRect backRect() { return sf::FloatRect({40.f, 40.f}, {140.f, 60.f}); }

static sf::FloatRect levelRect(int i)
{
    const int cols = 5;
    const float total = static_cast<float>(cols) * 140.f + static_cast<float>(cols - 1) * 40.f;
    const float col = static_cast<float>(i % cols);
    const float row = static_cast<float>(i / cols);
    return sf::FloatRect({WIDTH / 2.f - total / 2.f + col * 180.f, 210.f + row * 230.f},
                         {140.f, 140.f});
}

static sf::FloatRect pauseRect() { return sf::FloatRect({WIDTH - 84.f, 16.f}, {60.f, 60.f}); }

static sf::FloatRect endRect(int i)
{
    return sf::FloatRect({WIDTH / 2.f - 205.f + static_cast<float>(i) * 150.f, 420.f},
                         {110.f, 110.f});
}

void Game::handleClick(sf::Vector2i pixel)
{
    const sf::Vector2f mouse = window.mapPixelToCoords(pixel, window.getDefaultView());
    const sf::Vector2f world = window.mapPixelToCoords(pixel, view);

    if (screen == Screen::Menu)
    {
        if (menuStartRect().contains(mouse))
            startLevel(firstUnfinished());
        else if (menuLevelsRect().contains(mouse))
            screen = Screen::Levels;
        else if (menuExitRect().contains(mouse))
            window.close();
    }
    else if (screen == Screen::Levels)
    {
        if (backRect().contains(mouse))
        {
            screen = Screen::Menu;
            return;
        }
        for (int i = 0; i < LEVEL_COUNT; ++i)
        {
            if (levelRect(i).contains(mouse))
            {
                startLevel(i);
                return;
            }
        }
    }
    else if (paused)
    {
        if (endRect(0).contains(mouse))
            resetLevel();
        else if (endRect(1).contains(mouse))
            paused = false;
        else if (endRect(2).contains(mouse))
        {
            paused = false;
            screen = Screen::Levels;
        }
    }
    else if (state == State::Won || state == State::Lost)
    {
        if (endRect(0).contains(mouse))
            resetLevel();
        else if (endRect(1).contains(mouse))
            screen = Screen::Levels;
        else if (endRect(2).contains(mouse) && nextEnabled())
            startLevel(level + 1);
    }
    else if (pauseRect().contains(mouse))
    {
        togglePause();
    }
    else if (state == State::Intro)
    {
        state = State::Aiming;
    }
    else if (state == State::Aiming)
    {
        if (length(world - slingPos) < 40.f * std::max(1.f, camZoom))
        {
            state = State::Dragging;
            playSound("sfx_stretch");
        }
    }
    else if (state == State::Flying)
    {
        useAbility();
    }
}

void Game::handleEvents()
{
    while (const std::optional event = window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            window.close();
        }
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            if (key->code == sf::Keyboard::Key::Escape)
            {
                if (screen == Screen::Playing)
                {
                    if (state == State::Won || state == State::Lost)
                        screen = Screen::Levels;
                    else
                        togglePause();
                }
                else if (screen == Screen::Levels)
                    screen = Screen::Menu;
                else
                    window.close();
            }
            else if (key->code == sf::Keyboard::Key::R && screen == Screen::Playing)
            {
                resetLevel();
            }
        }
        else if (const auto* press = event->getIf<sf::Event::MouseButtonPressed>())
        {
            if (press->button == sf::Mouse::Button::Left)
                handleClick(press->position);
        }
        else if (const auto* release = event->getIf<sf::Event::MouseButtonReleased>())
        {
            if (release->button == sf::Mouse::Button::Left && screen == Screen::Playing &&
                !paused && state == State::Dragging)
                launchBird();
        }
    }
}

void Game::drawText(sf::Text& text, const std::string& str, sf::Vector2f center)
{
    if (!resources.hasFont())
        return;

    text.setString(str);
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    text.setPosition(center);
    window.draw(text);
}

void Game::drawButton(const sf::FloatRect& rect, bool enabled)
{
    const sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    const bool hover = enabled && rect.contains(mouse);

    sf::RectangleShape r(rect.size);
    r.setPosition(rect.position);
    if (!enabled)
        r.setFillColor(sf::Color(60, 60, 60, 200));
    else
        r.setFillColor(hover ? sf::Color(95, 125, 195, 240) : sf::Color(55, 80, 140, 230));
    r.setOutlineColor(enabled ? sf::Color::White : sf::Color(130, 130, 130));
    r.setOutlineThickness(3.f);
    window.draw(r);
}

void Game::drawIcon(Icon icon, sf::Vector2f center, bool enabled)
{
    const sf::Color c = enabled ? sf::Color::White : sf::Color(130, 130, 130);

    if (icon == Icon::Restart)
    {
        sf::CircleShape ring(20.f);
        ring.setOrigin({20.f, 20.f});
        ring.setPosition(center);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineColor(c);
        ring.setOutlineThickness(6.f);
        window.draw(ring);

        sf::CircleShape head(11.f, 3);
        head.setOrigin({11.f, 11.f});
        head.setPosition(center + sf::Vector2f(20.f, 0.f));
        head.setRotation(sf::degrees(180.f));
        head.setFillColor(c);
        window.draw(head);
    }
    else if (icon == Icon::Levels)
    {
        for (float dx : {-13.f, 13.f})
        {
            for (float dy : {-13.f, 13.f})
            {
                sf::RectangleShape sq({22.f, 22.f});
                sq.setOrigin({11.f, 11.f});
                sq.setPosition(center + sf::Vector2f(dx, dy));
                sq.setFillColor(c);
                window.draw(sq);
            }
        }
    }
    else if (icon == Icon::Next)
    {
        sf::CircleShape tri(28.f, 3);
        tri.setOrigin({28.f, 28.f});
        tri.setPosition(center + sf::Vector2f(4.f, 0.f));
        tri.setRotation(sf::degrees(90.f));
        tri.setFillColor(c);
        window.draw(tri);
    }
    else if (icon == Icon::Pause)
    {
        for (float dx : {-9.f, 9.f})
        {
            sf::RectangleShape bar({10.f, 30.f});
            bar.setOrigin({5.f, 15.f});
            bar.setPosition(center + sf::Vector2f(dx, 0.f));
            bar.setFillColor(c);
            window.draw(bar);
        }
    }
}

void Game::drawStar(sf::Vector2f center, float radius, bool lit)
{
    sf::ConvexShape star(10);
    for (int i = 0; i < 10; ++i)
    {
        const float angle = -1.5708f + static_cast<float>(i) * 0.62832f;
        const float r = (i % 2 == 0) ? radius : radius * 0.42f;
        star.setPoint(static_cast<std::size_t>(i),
                      {center.x + r * std::cos(angle), center.y + r * std::sin(angle)});
    }
    star.setFillColor(lit ? sf::Color(255, 205, 40) : sf::Color(70, 70, 80, 210));
    star.setOutlineColor(lit ? sf::Color(150, 100, 10) : sf::Color(30, 30, 40));
    star.setOutlineThickness(3.f);
    window.draw(star);
}

void Game::drawMenu()
{
    banner.setCharacterSize(64);
    drawText(banner, "ANGRY BIRDS LITE", {WIDTH / 2.f, 160.f});
    drawBird({WIDTH / 2.f - 440.f, 160.f}, 0.f, BirdType::Red);
    drawBird({WIDTH / 2.f + 440.f, 160.f}, 0.f, BirdType::Yellow);

    drawButton(menuStartRect());
    drawButton(menuLevelsRect());
    drawButton(menuExitRect());
    ui.setCharacterSize(36);
    drawText(ui, "START", menuStartRect().position + menuStartRect().size / 2.f);
    drawText(ui, "LEVELS", menuLevelsRect().position + menuLevelsRect().size / 2.f);
    drawText(ui, "EXIT", menuExitRect().position + menuExitRect().size / 2.f);
}

void Game::drawLevels()
{
    banner.setCharacterSize(56);
    drawText(banner, "SELECT LEVEL", {WIDTH / 2.f, 140.f});

    drawButton(backRect());
    ui.setCharacterSize(30);
    drawText(ui, "BACK", backRect().position + backRect().size / 2.f);

    for (int i = 0; i < LEVEL_COUNT; ++i)
    {
        const sf::FloatRect r = levelRect(i);
        drawButton(r);
        ui.setCharacterSize(64);
        drawText(ui, std::to_string(i + 1), r.position + r.size / 2.f);
        for (int k = 0; k < 3; ++k)
            drawStar({r.position.x + r.size.x / 2.f + (static_cast<float>(k) - 1.f) * 40.f,
                      r.position.y + r.size.y + 34.f},
                     15.f, bestStars[i] > k);
    }
}

void Game::drawEndScreen()
{
    sf::RectangleShape shade({WIDTH, HEIGHT});
    shade.setFillColor(sf::Color(0, 0, 0, 140));
    window.draw(shade);

    sf::RectangleShape panel({600.f, 460.f});
    panel.setPosition({WIDTH / 2.f - 300.f, 110.f});
    panel.setFillColor(sf::Color(20, 30, 50, 230));
    panel.setOutlineColor(sf::Color::White);
    panel.setOutlineThickness(3.f);
    window.draw(panel);

    if (state == State::Won)
    {
        for (int i = 0; i < 3; ++i)
        {
            const bool middle = i == 1;
            drawStar({WIDTH / 2.f + (static_cast<float>(i) - 1.f) * 130.f, middle ? 200.f : 225.f},
                     middle ? 62.f : 48.f, resultStars > i);
        }
        ui.setCharacterSize(40);
        drawText(ui, "Score: " + std::to_string(score), {WIDTH / 2.f, 320.f});
    }
    else
    {
        banner.setCharacterSize(56);
        drawText(banner, "LEVEL FAILED", {WIDTH / 2.f, 260.f});
    }

    const bool nextOk = nextEnabled();
    for (int i = 0; i < 3; ++i)
    {
        const bool enabled = i < 2 || nextOk;
        const sf::FloatRect r = endRect(i);
        drawButton(r, enabled);
        const Icon icon = i == 0 ? Icon::Restart : (i == 1 ? Icon::Levels : Icon::Next);
        drawIcon(icon, r.position + r.size / 2.f, enabled);
    }
}

void Game::drawPauseButton()
{
    drawButton(pauseRect());
    drawIcon(Icon::Pause, pauseRect().position + pauseRect().size / 2.f, true);
}

void Game::drawPauseScreen()
{
    sf::RectangleShape shade({WIDTH, HEIGHT});
    shade.setFillColor(sf::Color(0, 0, 0, 140));
    window.draw(shade);

    sf::RectangleShape panel({600.f, 460.f});
    panel.setPosition({WIDTH / 2.f - 300.f, 110.f});
    panel.setFillColor(sf::Color(20, 30, 50, 230));
    panel.setOutlineColor(sf::Color::White);
    panel.setOutlineThickness(3.f);
    window.draw(panel);

    banner.setCharacterSize(56);
    drawText(banner, "PAUSED", {WIDTH / 2.f, 260.f});

    const Icon icons[3] = {Icon::Restart, Icon::Next, Icon::Levels};
    for (int i = 0; i < 3; ++i)
    {
        const sf::FloatRect r = endRect(i);
        drawButton(r);
        drawIcon(icons[i], r.position + r.size / 2.f, true);
    }
}
