#include "system_info/user_info.h"

#include <pwd.h>
#include <string>
#include <unordered_map>

uid_t GetUid(std::string name) {
    static std::unordered_map<std::string, uid_t> UidsCache;
    if (!UidsCache.empty()) {
        return UidsCache[name];
    }
    setpwent();
    while (auto* user = getpwent()) {
        UidsCache[user->pw_name] = user->pw_uid;
    }
    endpwent();
    return UidsCache[name];
}

std::string GetUsername(uid_t uid) {
    static std::unordered_map<uid_t, std::string> userNamesCache;
    if (!userNamesCache.empty()) {
        return userNamesCache[uid];
    }
    setpwent();
    while (auto* user = getpwent()) {
        userNamesCache[user->pw_uid] = user->pw_name;
    }
    endpwent();
    return userNamesCache[uid];
}
