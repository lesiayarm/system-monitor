#pragma once

#include <pwd.h>
#include <string>

uid_t GetUid(std::string name);

std::string GetUsername(uid_t uid);
