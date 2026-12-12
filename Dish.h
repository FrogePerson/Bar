#pragma once
#include <string>
#include <json/json.h>

struct Dish {
    int id;
    std::string name;
    int cost;
    std::string imageUrl;
    std::string description;
    bool recommended;
    std::string category;
    int likes = 0;

    Dish(int id, std::string name, int cost, std::string imageUrl, std::string description, bool recommended, std::string category, int likes) : id(id), name(name), cost(cost), imageUrl(imageUrl), description(description), recommended(recommended), category(category), likes(likes){}

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["name"] = name;
        ret["cost"] = cost;
        ret["imageUrl"] = imageUrl;
        ret["description"] = description;
        ret["recommended"] = recommended;
        ret["category"] = category;
        ret["likes"] = likes;
        return ret;
    }
};