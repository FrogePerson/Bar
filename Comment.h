#pragma once
#include <string>
#include <json/json.h>
#include <vector>

struct Comment {
    int id;
    std::string name;
    std::string txt;
    std::string commentatorId;

    Comment(int id, std::string name, std::string txt, std::string commentatorId) : id(id), name(name), txt(txt), commentatorId(commentatorId) {}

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

    
    CommentBox(int id, std::string name, std::vector<Comment> comments, std::string place) : id(id), name(name), comments(comments), place(place) {}

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["name"] = name;

        Json::Value commentsJson(Json::arrayValue);
        for (const auto& cmt : comments) {
            commentsJson.append(cmt.toJson());
        }
        ret["comments"] = commentsJson;
        return ret;
    }
};