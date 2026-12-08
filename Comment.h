#pragma once
#include <string>
#include <utility>
#include <vector>
#include <json/json.h>

struct Comment {
    int id;
    std::string name;
    std::string txt;
    std::string commentatorId;

    Comment(int id, std::string name, std::string txt, std::string commentatorId)
        : id(id), name(std::move(name)), txt(std::move(txt)), commentatorId(std::move(commentatorId)) {
    }

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["name"] = name;
        ret["txt"] = txt;
        ret["commentatorId"] = commentatorId;
        return ret;
    }
};

struct CommentBox {
    int id;
    std::string name;
    std::vector<Comment> comments;
    std::string place;
    bool isActive;

    CommentBox(int id, std::string name, std::vector<Comment> comments, std::string place, bool isActive = true)
        : id(id),
        name(std::move(name)),
        comments(std::move(comments)),
        place(std::move(place)),
        isActive(isActive) {
    }

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["name"] = name;
        ret["place"] = place;
        ret["isActive"] = isActive;

        Json::Value commentsJson(Json::arrayValue);
        for (const auto& cmt : comments) {
            commentsJson.append(cmt.toJson());
        }
        ret["comments"] = commentsJson;
        return ret;
    }
};