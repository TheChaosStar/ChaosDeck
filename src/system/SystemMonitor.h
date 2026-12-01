#pragma once
#include <string>

class SystemMonitor {
public:
	static std::string getCurrentTimeStr();
	static int getBatteryPercentage();
	static bool isNetworkConnected();
	static int getVolume();
	static void setVolume(int percent);
	static int getBrightness();
	static void setBrightness(int percent);
	static std::string getLocalIPAddress();
	static std::string getFreeDiskSpaceStr();
};