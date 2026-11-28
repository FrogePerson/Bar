#pragma once
#include <drogon/HttpController.h>

class GalleryController : public drogon::HttpController<GalleryController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(GalleryController::getGallery, "/api/gallery", drogon::Get);
    METHOD_LIST_END

        void getGallery(const drogon::HttpRequestPtr& req,
            std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};