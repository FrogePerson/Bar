#pragma once
#include <drogon/HttpController.h>

class LogoController : public drogon::HttpController<LogoController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(LogoController::getLogo, "/api/logo", drogon::Get);

    ADD_METHOD_TO(LogoController::getLogo, "/api/admin/logo", drogon::Get);
    ADD_METHOD_TO(LogoController::updateLogo, "/api/admin/logo", drogon::Post);
    ADD_METHOD_TO(LogoController::deleteLogo, "/api/admin/logo", drogon::Delete);
    METHOD_LIST_END

        void getLogo(const drogon::HttpRequestPtr& req,
            std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void updateLogo(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void deleteLogo(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};