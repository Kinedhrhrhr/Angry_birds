#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>

#include "Save.h"

void loadProgress(const std::string& path, int* stars, int count)
{
    std::ifstream file(path);
    if (!file)
        return;

    nlohmann::json j = nlohmann::json::parse(file, nullptr, false);
    if (j.is_discarded() || !j.contains("stars") || !j["stars"].is_array())
        return;

    const auto& list = j["stars"];
    for (int i = 0; i < count && i < static_cast<int>(list.size()); ++i)
    {
        if (list[static_cast<std::size_t>(i)].is_number_integer())
            stars[i] = std::clamp(list[static_cast<std::size_t>(i)].get<int>(), 0, 3);
    }
}

void saveProgress(const std::string& path, const int* stars, int count)
{
    nlohmann::json j;
    j["stars"] = nlohmann::json::array();
    for (int i = 0; i < count; ++i)
        j["stars"].push_back(stars[i]);

    std::ofstream file(path);
    if (file)
        file << j.dump(2) << "\n";
}
