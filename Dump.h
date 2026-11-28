#pragma once
#include <string>
#include <json/json.h>

struct Dump {
    int id;
    std::string name;
    bool status;
    int date;


    Dump(int id, std::string name, bool status ,int date) : id(id), name(name), status(status), date(date) {}

    Json::Value toJson() const {
        Json::Value ret;
        ret["id"] = id;
        ret["name"] = name;
        ret["status"] = status;
        ret["date"] = date;
        return ret;
    }
};