#pragma once
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "Global.h"

struct BirdHull
{
    std::vector<sf::Vector2f> pts;
    sf::Vector2f spriteOffset;
    sf::Vector2f artSize;
    float left = 0.f;
    float right = 0.f;
    float halfH = 0.f;
};

class Resources
{
public:
    Resources();

    const sf::Font& font() const { return font_; }
    bool hasFont() const { return hasFont_; }

    const sf::Texture* texture(const std::string& name);
    const BirdHull* hull(BirdType type);

    void playSound(const std::string& name, const std::string& fallback = "");
    void playLevelMusic(int level);
    void playMenuMusic();
    void stopMusic();
    void pauseMusic();
    void resumeMusic();
    void update();

private:
    static std::string findAudio(const std::string& base);
    void startMusic(const std::string& key, const std::string& path);
    const sf::SoundBuffer* buffer(const std::string& name);
    std::optional<BirdHull> buildHull(BirdType type);

    sf::Font font_;
    bool hasFont_ = false;
    std::map<std::string, std::optional<sf::Texture>> textures_;
    std::map<BirdType, std::optional<BirdHull>> hulls_;
    std::map<std::string, std::optional<sf::SoundBuffer>> buffers_;
    std::deque<sf::Sound> sounds_;
    sf::Music music_;
    std::string currentMusic_;
    std::string menuPath_;
    bool menuSearched_ = false;
};
