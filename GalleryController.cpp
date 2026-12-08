#include "GalleryController.h"
#include "GalleryRepository.h"
#include "ImgService.h"
#include <ctime>

void GalleryController::getGallery(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto sections = GalleryRepository::SelectAllSections();
        Json::Value arr(Json::arrayValue);
        for (const auto& sec : sections) {
            arr.append(sec.toJson());
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(arr));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getGallery: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getGallery: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

namespace {
    std::string trimGalleryStr(const std::string& s) {
        const auto start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        const auto end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }

    std::string getParamSafe(const drogon::SafeStringMap<std::string>& params,
        const std::string& key,
        const std::string& def = "") {
        auto it = params.find(key);
        return (it != params.end()) ? it->second : def;
    }

    bool isValidBlockType(const std::string& type) {
        return type == "overview" || type == "hall" || type == "kitchen";
    }

    int extractIdParam(const drogon::HttpRequestPtr& req) {
        auto json = req->getJsonObject();
        if (json && json->isMember("id") && (*json)["id"].isInt()) {
            return (*json)["id"].asInt();
        }
        std::string idStr = req->getParameter("id");
        if (!idStr.empty()) {
            return std::stoi(idStr);
        }
        return 0;
    }
} // namespace

void GalleryController::addSection(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Ошибка парсинга формы");
            callback(resp);
            return;
        }

        const auto& params = fileUpload.getParameters();
        const auto& files = fileUpload.getFiles();

        std::string title = trimGalleryStr(getParamSafe(params, "title"));
        std::string blockType = trimGalleryStr(getParamSafe(params, "blockType", "hall"));
        std::string slug = trimGalleryStr(getParamSafe(params, "slug"));

        if (title.empty() || !isValidBlockType(blockType)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Заголовок и корректный тип блока обязательны");
            callback(resp);
            return;
        }

        if (slug.empty()) {
            slug = blockType + "_" + std::to_string(std::time(nullptr));
        }

        int sortOrder = 0;
        std::string sortStr = trimGalleryStr(getParamSafe(params, "sortOrder", "0"));
        if (!sortStr.empty()) {
            sortOrder = std::stoi(sortStr);
        }

        std::string imageUrl = "/img/dish-placeholder.png";
        if (!files.empty() && files[0].fileLength() > 0) {
            imageUrl = ImgService::SaveImg(files[0]);
        }

        std::string caption = trimGalleryStr(getParamSafe(params, "caption", title));
        std::vector<GalleryImage> images;
        images.emplace_back(0, 0, std::move(imageUrl), std::move(caption), 1);

        GallerySection newSec(
            0,
            std::move(slug),
            std::move(blockType),
            trimGalleryStr(getParamSafe(params, "subtitle")),
            std::move(title),
            trimGalleryStr(getParamSafe(params, "leadText")),
            trimGalleryStr(getParamSafe(params, "bodyText")),
            trimGalleryStr(getParamSafe(params, "highlightText")),
            trimGalleryStr(getParamSafe(params, "videoUrl")),
            sortOrder,
            std::move(images)
        );

        if (!GalleryRepository::AddSection(newSec)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpJsonResponse(newSec.toJson());
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        std::string err = e.base().what();
        LOG_ERROR << "DB Error in addSection: " << err;
        auto resp = drogon::HttpResponse::newHttpResponse();
        if (err.find("unique") != std::string::npos || err.find("duplicate") != std::string::npos) {
            resp->setStatusCode(drogon::k409Conflict);
            resp->setBody("Блок с таким slug уже существует");
        }
        else {
            resp->setStatusCode(drogon::k500InternalServerError);
        }
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in addSection: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k400BadRequest);
        resp->setBody("Некорректные данные раздела");
        callback(resp);
    }
}

void GalleryController::updateSection(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json ||
            !json->isMember("id") || !(*json)["id"].isInt() ||
            !json->isMember("title") || !(*json)["title"].isString()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректные данные блока");
            callback(resp);
            return;
        }

        int id = (*json)["id"].asInt();
        std::string title = trimGalleryStr((*json)["title"].asString());
        std::string slug = json->isMember("slug") ? trimGalleryStr((*json)["slug"].asString()) : "";
        std::string blockType = json->isMember("blockType") ? trimGalleryStr((*json)["blockType"].asString()) : "hall";

        if (id <= 0 || title.empty() || slug.empty() || !isValidBlockType(blockType)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("ID, slug, заголовок и тип блока обязательны");
            callback(resp);
            return;
        }

        GallerySection sec(
            id,
            std::move(slug),
            std::move(blockType),
            json->isMember("subtitle") ? trimGalleryStr((*json)["subtitle"].asString()) : "",
            std::move(title),
            json->isMember("leadText") ? trimGalleryStr((*json)["leadText"].asString()) : "",
            json->isMember("bodyText") ? trimGalleryStr((*json)["bodyText"].asString()) : "",
            json->isMember("highlightText") ? trimGalleryStr((*json)["highlightText"].asString()) : "",
            json->isMember("videoUrl") ? trimGalleryStr((*json)["videoUrl"].asString()) : "",
            json->isMember("sortOrder") ? (*json)["sortOrder"].asInt() : 0
        );

        if (!GalleryRepository::UpdateSection(sec)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Блок не найден");
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(sec.toJson()));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        std::string err = e.base().what();
        LOG_ERROR << "DB Error in updateSection: " << err;
        auto resp = drogon::HttpResponse::newHttpResponse();
        if (err.find("unique") != std::string::npos || err.find("duplicate") != std::string::npos) {
            resp->setStatusCode(drogon::k409Conflict);
            resp->setBody("Блок с таким slug уже существует");
        }
        else {
            resp->setStatusCode(drogon::k500InternalServerError);
        }
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in updateSection: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void GalleryController::deleteSection(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = extractIdParam(req);
        if (id <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный id раздела");
            callback(resp);
            return;
        }

        if (!GalleryRepository::DeleteSection(id)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Раздел не найден");
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        resp->setBody("Раздел удалён");
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteSection: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteSection: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void GalleryController::addImage(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0 || fileUpload.getFiles().empty() || fileUpload.getFiles()[0].fileLength() == 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Необходимо выбрать файл изображения");
            callback(resp);
            return;
        }

        const auto& params = fileUpload.getParameters();
        int sectionId = std::stoi(getParamSafe(params, "sectionId", "0"));
        if (sectionId <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Не указан sectionId");
            callback(resp);
            return;
        }

        int sortOrder = std::stoi(getParamSafe(params, "sortOrder", "0"));
        std::string caption = trimGalleryStr(getParamSafe(params, "caption"));
        std::string imageUrl = ImgService::SaveImg(fileUpload.getFiles()[0]);

        GalleryImage img(0, sectionId, std::move(imageUrl), std::move(caption), sortOrder);
        if (!GalleryRepository::AddImage(img)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpJsonResponse(img.toJson());
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in addImage: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in addImage: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
    }
}

void GalleryController::updateImage(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Ошибка парсинга формы изображения");
            callback(resp);
            return;
        }

        const auto& params = fileUpload.getParameters();
        const auto& files = fileUpload.getFiles();

        int id = std::stoi(getParamSafe(params, "id", "0"));
        if (id <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Не указан id изображения");
            callback(resp);
            return;
        }

        std::string caption = trimGalleryStr(getParamSafe(params, "caption"));
        int sortOrder = std::stoi(getParamSafe(params, "sortOrder", "0"));

        // Если новый файл не передан — оставляем пустую строку, репозиторий сохранит старую картинку
        std::string imageUrl;
        if (!files.empty() && files[0].fileLength() > 0) {
            imageUrl = ImgService::SaveImg(files[0]);
        }

        GalleryImage img(id, 0, std::move(imageUrl), std::move(caption), sortOrder);
        if (!GalleryRepository::UpdateImage(img)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Изображение не найдено");
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(img.toJson()));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in updateImage: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in updateImage: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
    }
}

void GalleryController::deleteImage(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = extractIdParam(req);
        if (id <= 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный id изображения");
            callback(resp);
            return;
        }

        if (!GalleryRepository::DeleteImage(id)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Изображение не найдено");
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        resp->setBody("Изображение удалено");
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteImage: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteImage: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}