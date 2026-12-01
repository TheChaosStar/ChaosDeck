#include "SystemMonitor.h"
#include <filesystem>
#include <fstream>
#include <ctime>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <ifaddrs.h>
#include <arpa/inet.h>

namespace fs = std::filesystem;

std::string SystemMonitor::getCurrentTimeStr() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", local->tm_hour, local->tm_min);
    return std::string(buf);
}

int SystemMonitor::getBatteryPercentage() {
    for (const char* bat : { "/sys/class/power_supply/BAT0/capacity", "/sys/class/power_supply/BAT1/capacity" }) {
        if (fs::exists(bat)) {
            std::ifstream file(bat);
            int cap = -1;
            if (file >> cap) return cap;
        }
    }
    return -1;
}

bool SystemMonitor::isNetworkConnected() {
    std::string netDir = "/sys/class/net";
    if (!fs::exists(netDir)) return false;

    for (const auto& entry : fs::directory_iterator(netDir)) {
        if (entry.path().filename() == "lo") continue;
        fs::path operstate = entry.path() / "operstate";
        if (fs::exists(operstate)) {
            std::ifstream file(operstate);
            std::string state;
            if (file >> state && state == "up") return true;
        }
    }
    return false;
}

int SystemMonitor::getVolume()
{
    FILE* pipe = popen("pactl get-sink-volume @DEFAULT_SINK@ 2>/dev/null | grep -oP '\\d+%' | head -1 | tr -d '%'", "r");
    if (!pipe) return 80;
    int vol = 80;
    if (fscanf(pipe, "%d", &vol) != 1) vol = 80;
    pclose(pipe);
    return std::clamp(vol, 0, 100);
}

void SystemMonitor::setVolume(int percent)
{
    percent = std::clamp(percent, 0, 100);
    std::string cmd = "pactl set-sink-volume @DEFAULT_SINK@ " + std::to_string(percent) + "% >/dev/null 2>&1 &";
    std::system(cmd.c_str());
}

int SystemMonitor::getBrightness()
{
    std::error_code ec;
    const fs::path backlightDir = "/sys/class/backlight";
    if (!fs::exists(backlightDir, ec) || !fs::is_directory(backlightDir, ec)) {
        return 100;
    }

    for (const auto& entry : fs::directory_iterator(backlightDir, ec)) {
        fs::path cur = entry.path() / "brightness";
        fs::path max = entry.path() / "max_brightness";
        if (fs::exists(cur, ec) && fs::exists(max, ec)) {
            int c = 0, m = 100;
            std::ifstream(cur) >> c;
            std::ifstream(max) >> m;
            if (m > 0) return std::clamp((c * 100) / m, 0, 100);
        }
    }
    return 100;
}

void SystemMonitor::setBrightness(int percent)
{
    percent = std::clamp(percent, 5, 100);
    std::string cmd = "brightnessctl set " + std::to_string(percent) + "% >/dev/null 2>&1 &";
    std::system(cmd.c_str());
}

std::string SystemMonitor::getLocalIPAddress()
{
    struct ifaddrs* ifAddrStruct = nullptr;
    getifaddrs(&ifAddrStruct);
    std::string ip = "Non connecte";
    for (struct ifaddrs* ifa = ifAddrStruct; ifa != nullptr; ifa = ifa->ifa_next) {
        if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
        if (std::string(ifa->ifa_name) == "lo") continue;
        char buf[INET_ADDRSTRLEN];
        void* tmpAddrPtr = &((struct sockaddr_in*)ifa->ifa_addr)->sin_addr;
        inet_ntop(AF_INET, tmpAddrPtr, buf, INET_ADDRSTRLEN);
        ip = buf;
        break;
    }
    if (ifAddrStruct) freeifaddrs(ifAddrStruct);
    return ip;
}

std::string SystemMonitor::getFreeDiskSpaceStr()
{
    std::error_code ec;
    auto space = fs::space("/", ec);
    if (ec) return "Inconnu";
    double freeGb = static_cast<double>(space.available) / (1024.0 * 1024.0 * 1024.0);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.1f Go libres", freeGb);
    return std::string(buf);
}
