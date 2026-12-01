#pragma once
#include "../models/CoreItem.h"
#include <string>
#include <vector>

class CoreDownloader {
private:
    std::string m_coresDir;
    std::string m_baseUrl;
    std::vector<CoreItem> m_cores;
    std::string resolveCoresDir() const;

public:
    CoreDownloader(const std::string& arch = "x86_64");
    bool fetchAvailableCores();
    void refreshLocalStatus();
    bool installCore(int index);
    const std::vector<CoreItem>& getCores() const { return m_cores; }
};