#pragma once
#include <drogon/HttpController.h>

class CommentController : public drogon::HttpController<CommentController> {
public:
    METHOD_LIST_BEGIN
        ADD_METHOD_TO(CommentController::getCommentBoxByPlace, "/api/comments", drogon::Get);
        ADD_METHOD_TO(CommentController::comment, "/api/comment", drogon::Post);
    METHOD_LIST_END

        void getCommentBoxByPlace(const drogon::HttpRequestPtr& req,
            std::function<void(const drogon::HttpResponsePtr&)>&& callback);

    void comment(const drogon::HttpRequestPtr& req,
        std::function<void(const drogon::HttpResponsePtr&)>&& callback);
};