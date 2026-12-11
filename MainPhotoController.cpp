#include "MainPhotoController.h"
#include "MainPhotoRepository.h"
#include "ImgService.h"

void MainPhotoController::getMainPhoto(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string imageUrl = MainPhotoRepository::GetMainPhoto();

        Json::Value ret;
        ret["imageUrl"] = imageUrl;
        ret["isDefault"] = (imageUrl == MainPhotoRepository::kDefaultPhoto);

        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getMainPhoto: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getMainPhoto: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void MainPhotoController::updateMainPhoto(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0 || fileUpload.getFiles().empty() || fileUpload.getFiles()[0].fileLength() == 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Файл изображения не передан");
            callback(resp);
            return;
        }

        std::string oldUrl = MainPhotoRepository::GetMainPhoto();
        std::string newUrl = ImgService::SaveImg(fileUpload.getFiles()[0]);

        if (!MainPhotoRepository::UpdateMainPhoto(newUrl)) {
            // Откатываем загруженный файл, если БД не обновилась
            ImgService::DeleteImg(newUrl);
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            resp->setBody("Не удалось сохранить ссылку в БД");
            callback(resp);
            return;
        }

        if (!oldUrl.empty() && oldUrl != newUrl && oldUrl != MainPhotoRepository::kDefaultPhoto) {
            ImgService::DeleteImg(oldUrl);
        }

        Json::Value ret;
        ret["imageUrl"] = newUrl;
        ret["isDefault"] = false;

        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in updateMainPhoto: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in updateMainPhoto: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void MainPhotoController::deleteMainPhoto(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string oldUrl = MainPhotoRepository::GetMainPhoto();

        if (!MainPhotoRepository::ResetMainPhoto()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        if (!oldUrl.empty() && oldUrl != MainPhotoRepository::kDefaultPhoto) {
            ImgService::DeleteImg(oldUrl);
        }

        Json::Value ret;
        ret["imageUrl"] = MainPhotoRepository::kDefaultPhoto;
        ret["isDefault"] = true;

        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteMainPhoto: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteMainPhoto: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}