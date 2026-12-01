#pragma once
#include <string>

struct CoreItem {
    std::string name;
    std::string filename;
    std::string soFilename;
    std::string downloadUrl;
    bool isInstalled = false;
};