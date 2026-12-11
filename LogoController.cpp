#include "LogoController.h"
#include "LogoRepository.h"
#include "ImgService.h"

void LogoController::getLogo(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string imageUrl = LogoRepository::GetLogo();

        Json::Value ret;
        ret["imageUrl"] = imageUrl;
        ret["isDefault"] = (imageUrl == LogoRepository::kDefaultLogo);

        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getLogo: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getLogo: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void LogoController::updateLogo(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0 || fileUpload.getFiles().empty() || fileUpload.getFiles()[0].fileLength() == 0) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Файл логотипа не передан");
            callback(resp);
            return;
        }

        std::string oldUrl = LogoRepository::GetLogo();
        std::string newUrl = ImgService::SaveImg(fileUpload.getFiles()[0]);

        if (!LogoRepository::UpdateLogo(newUrl)) {
            ImgService::DeleteImg(newUrl);
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            resp->setBody("Не удалось сохранить ссылку в БД");
            callback(resp);
            return;
        }

        if (!oldUrl.empty() && oldUrl != newUrl && oldUrl != LogoRepository::kDefaultLogo) {
            ImgService::DeleteImg(oldUrl);
        }

        Json::Value ret;
        ret["imageUrl"] = newUrl;
        ret["isDefault"] = false;

        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in updateLogo: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in updateLogo: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void LogoController::deleteLogo(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string oldUrl = LogoRepository::GetLogo();

        if (!LogoRepository::ResetLogo()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        if (!oldUrl.empty() && oldUrl != LogoRepository::kDefaultLogo) {
            ImgService::DeleteImg(oldUrl);
        }

        Json::Value ret;
        ret["imageUrl"] = LogoRepository::kDefaultLogo;
        ret["isDefault"] = true;

        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteLogo: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteLogo: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}