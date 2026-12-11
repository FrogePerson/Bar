#pragma once
#include <string>

class MainPhotoRepository {
public:
    static inline const std::string kDefaultPhoto = "/img/i.png";

    static std::string GetMainPhoto();
    static bool UpdateMainPhoto(const std::string& imageUrl);
    static bool ResetMainPhoto();
};