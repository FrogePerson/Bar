#include "ImgService.h"
#include <drogon/drogon.h>

std::string ImgService::SaveImg(const drogon::HttpFile& img)
{
    auto client = drogon::app().getDbClient();
    std::string ext = std::string(img.getFileExtension());

    if (ImgName == 0) {
        auto res = client->execSqlSync("SELECT num FROM img_name WHERE id = 1 LIMIT 1");
        if (!res.empty()) {
            ImgName = res[0]["num"].as<int>();
        }
        else {
            ImgName = 1;
        }
    }
    ImgName++;

    client->execSqlSync(
        "UPDATE img_name SET num = $1 WHERE id = 1", ImgName
    );

    std::string fileName = std::to_string(ImgName);

    img.saveAs("/app/img/" + fileName);

    std::string imageUrl = "/img/" + fileName;

    return imageUrl;
}

bool ImgService::DeleteImg(const std::string& url)
{

    if (url != "/img/dish-placeholder.png" && !url.empty()) {

        std::string physicalPath = "/app" + url;

        std::error_code ec;
        if (std::filesystem::remove(physicalPath, ec)) {
            LOG_INFO << "Успешно удален файл: " << physicalPath;
        }
        else {
            LOG_WARN << "Не удалось удалить файл (возможно он уже удален): " << ec.message();
        }
    }

    return true;
}
