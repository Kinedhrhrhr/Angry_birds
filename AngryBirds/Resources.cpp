#include <algorithm>
#include <cmath>
#include <cstddef>
#include <filesystem>

#include "Resources.h"

namespace
{
float cross2(sf::Vector2f o, sf::Vector2f a, sf::Vector2f b)
{
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

std::vector<sf::Vector2f> convexHull(std::vector<sf::Vector2f> p)
{
    std::sort(p.begin(), p.end(), [](const sf::Vector2f& a, const sf::Vector2f& b)
              { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    p.erase(std::unique(p.begin(), p.end()), p.end());
    if (p.size() < 3)
        return p;

    std::vector<sf::Vector2f> h(2 * p.size());
    std::size_t k = 0;
    for (std::size_t i = 0; i < p.size(); ++i)
    {
        while (k >= 2 && cross2(h[k - 2], h[k - 1], p[i]) <= 0.f)
            --k;
        h[k++] = p[i];
    }
    for (std::size_t i = p.size() - 1, t = k + 1; i > 0; --i)
    {
        while (k >= t && cross2(h[k - 2], h[k - 1], p[i - 1]) <= 0.f)
            --k;
        h[k++] = p[i - 1];
    }
    h.resize(k - 1);
    return h;
}
}

Resources::Resources()
{
    const char* fonts[] = {"assets/font.ttf",
                           "C:/Windows/Fonts/arial.ttf",
                           "C:/Windows/Fonts/segoeui.ttf",
                           "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
                           "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
                           "/System/Library/Fonts/Helvetica.ttc",
                           "/Library/Fonts/Arial.ttf"};
    for (const char* path : fonts)
    {
        if (font_.openFromFile(path))
        {
            hasFont_ = true;
            break;
        }
    }
}

const sf::Texture* Resources::texture(const std::string& name)
{
    auto it = textures_.find(name);
    if (it == textures_.end())
    {
        std::optional<sf::Texture> loaded;
        sf::Texture tex;
        const std::string path = "assets/" + name + ".png";
        if (std::filesystem::exists(path) && tex.loadFromFile(path))
        {
            tex.setSmooth(true);
            if (name.rfind("ground_", 0) == 0)
                tex.setRepeated(true);
            loaded = std::move(tex);
        }
        it = textures_.emplace(name, std::move(loaded)).first;
    }
    return it->second ? &*it->second : nullptr;
}

const BirdHull* Resources::hull(BirdType type)
{
    auto it = hulls_.find(type);
    if (it == hulls_.end())
        it = hulls_.emplace(type, buildHull(type)).first;
    return it->second ? &*it->second : nullptr;
}

std::optional<BirdHull> Resources::buildHull(BirdType type)
{
    const BirdSpec& spec = birdSpec(type);
    if (!spec.triangle)
        return std::nullopt;

    const sf::Texture* tex = texture(spec.texture);
    if (!tex)
        return std::nullopt;

    const sf::Image image = tex->copyToImage();
    const sf::Vector2u size = image.getSize();

    std::vector<sf::Vector2f> pts;
    for (unsigned y = 0; y < size.y; ++y)
    {
        int lo = -1;
        int hi = -1;
        for (unsigned x = 0; x < size.x; ++x)
        {
            if (image.getPixel({x, y}).a > 40)
            {
                if (lo < 0)
                    lo = static_cast<int>(x);
                hi = static_cast<int>(x);
            }
        }
        if (lo < 0)
            continue;
        const float fy = static_cast<float>(y);
        pts.push_back({static_cast<float>(lo), fy});
        pts.push_back({static_cast<float>(lo), fy + 1.f});
        pts.push_back({static_cast<float>(hi + 1), fy});
        pts.push_back({static_cast<float>(hi + 1), fy + 1.f});
    }

    std::vector<sf::Vector2f> hull = convexHull(pts);
    if (hull.size() < 3)
        return std::nullopt;

    while (hull.size() > 8)
    {
        std::size_t best = 0;
        float bestArea = 1e30f;
        const std::size_t n = hull.size();
        for (std::size_t i = 0; i < n; ++i)
        {
            const float area = std::fabs(cross2(hull[(i + n - 1) % n], hull[i], hull[(i + 1) % n]));
            if (area < bestArea)
            {
                bestArea = area;
                best = i;
            }
        }
        hull.erase(hull.begin() + static_cast<std::ptrdiff_t>(best));
    }

    const float scale = HULL_ART_SIZE * spec.radius / static_cast<float>(std::max(size.x, size.y));
    const sf::Vector2f half(static_cast<float>(size.x) / 2.f, static_cast<float>(size.y) / 2.f);
    for (sf::Vector2f& p : hull)
        p = (p - half) * scale;

    float area = 0.f;
    float cx = 0.f;
    float cy = 0.f;
    for (std::size_t i = 0; i < hull.size(); ++i)
    {
        const sf::Vector2f a = hull[i];
        const sf::Vector2f b = hull[(i + 1) % hull.size()];
        const float c = a.x * b.y - b.x * a.y;
        area += c;
        cx += (a.x + b.x) * c;
        cy += (a.y + b.y) * c;
    }
    if (std::fabs(area) < 1e-3f)
        return std::nullopt;
    const sf::Vector2f centroid(cx / (3.f * area), cy / (3.f * area));

    BirdHull result;
    for (const sf::Vector2f& p : hull)
    {
        const sf::Vector2f q = p - centroid;
        result.pts.push_back(q);
        result.left = std::max(result.left, -q.x);
        result.right = std::max(result.right, q.x);
        result.halfH = std::max(result.halfH, q.y);
    }
    result.spriteOffset = -centroid;
    result.artSize = {static_cast<float>(size.x) * scale, static_cast<float>(size.y) * scale};
    return result;
}

std::string Resources::findAudio(const std::string& base)
{
    for (const char* ext : {".ogg", ".wav", ".mp3", ".flac"})
    {
        const std::string path = base + ext;
        if (std::filesystem::exists(path))
            return path;
    }
    return "";
}

const sf::SoundBuffer* Resources::buffer(const std::string& name)
{
    auto it = buffers_.find(name);
    if (it == buffers_.end())
    {
        std::optional<sf::SoundBuffer> loaded;
        const std::string path = findAudio("assets/" + name);
        if (!path.empty())
        {
            sf::SoundBuffer buf;
            if (buf.loadFromFile(path))
                loaded = std::move(buf);
        }
        it = buffers_.emplace(name, std::move(loaded)).first;
    }
    return it->second ? &*it->second : nullptr;
}

void Resources::playSound(const std::string& name, const std::string& fallback)
{
    std::string used = name;
    const sf::SoundBuffer* buf = buffer(name);
    if (!buf && !fallback.empty())
    {
        buf = buffer(fallback);
        used = fallback;
    }
    if (!buf)
        return;

    sounds_.emplace_back(*buf);
    sounds_.back().setVolume(std::clamp(SFX_VOLUME * sfxGain(used), 0.f, 100.f));
    sounds_.back().play();
}

void Resources::startMusic(const std::string& key, const std::string& path)
{
    music_.stop();
    currentMusic_.clear();
    if (!music_.openFromFile(path))
        return;
    music_.setLooping(true);
    music_.setVolume(MUSIC_VOLUME);
    music_.play();
    currentMusic_ = key;
}

void Resources::playLevelMusic(int level)
{
    std::string path = findAudio("assets/music_" + std::to_string(level + 1));
    if (path.empty())
        path = findAudio("assets/music");
    if (path.empty())
    {
        stopMusic();
        return;
    }
    startMusic("level", path);
}

void Resources::playMenuMusic()
{
    if (!menuSearched_)
    {
        menuPath_ = findAudio("assets/music_menu");
        menuSearched_ = true;
    }
    if (menuPath_.empty())
    {
        stopMusic();
        return;
    }
    if (currentMusic_ == "menu" && music_.getStatus() == sf::SoundSource::Status::Playing)
        return;
    startMusic("menu", menuPath_);
}

void Resources::stopMusic()
{
    currentMusic_.clear();
    if (music_.getStatus() != sf::SoundSource::Status::Stopped)
        music_.stop();
}

void Resources::pauseMusic()
{
    if (music_.getStatus() == sf::SoundSource::Status::Playing)
        music_.pause();
}

void Resources::resumeMusic()
{
    if (music_.getStatus() == sf::SoundSource::Status::Paused)
        music_.play();
}

void Resources::update()
{
    sounds_.erase(std::remove_if(sounds_.begin(), sounds_.end(),
                                 [](const sf::Sound& s)
                                 { return s.getStatus() == sf::SoundSource::Status::Stopped; }),
                  sounds_.end());
}
