#pragma once
#include <string>

void loadProgress(const std::string& path, int* stars, int count);
void saveProgress(const std::string& path, const int* stars, int count);
