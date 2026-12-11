#include "MainPhotoRepository.h"
#include <drogon/drogon.h>

std::string MainPhotoRepository::GetMainPhoto() {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "SELECT image_url FROM main_photo WHERE id = 1 LIMIT 1"
    );

    if (res.empty() || res[0]["image_url"].isNull()) {
        return kDefaultPhoto;
    }

    std::string url = res[0]["image_url"].as<std::string>();
    return url.empty() ? kDefaultPhoto : url;
}

bool MainPhotoRepository::UpdateMainPhoto(const std::string& imageUrl) {
    auto client = drogon::app().getDbClient();
    auto res = client->execSqlSync(
        "INSERT INTO main_photo (id, image_url, updated_at) "
        "VALUES (1, $1, NOW()) "
        "ON CONFLICT (id) "
        "DO UPDATE SET image_url = EXCLUDED.image_url, updated_at = NOW()",
        imageUrl
    );
    return res.affectedRows() > 0;
}

bool MainPhotoRepository::ResetMainPhoto() {
    return UpdateMainPhoto(kDefaultPhoto);
}