#pragma once
#include "../models/UserProfile.h"
#include <string>

class ProfileManager {
private:
	static std::string getConfigPath();

public:
	static void load(UserProfile& profile);
	static void save(const UserProfile& profile);
};