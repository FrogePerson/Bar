#pragma once
#include <string>

class LogoRepository {
public:
    static inline const std::string kDefaultLogo = "/img/vaz10.jpeg";

    static std::string GetLogo();
    static bool UpdateLogo(const std::string& imageUrl);
    static bool ResetLogo();
};