#pragma once
#include <string>
#include <json/json.h>
#include <ctime>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <utility>

enum BookingStatus : int { created, conformed, canceledByUser, canceledByAdmin};

struct Booking {
    int id;
    std::string userId;
    int64_t userNumber;
    std::tm startTime;
    int sumUsers;
    std::string description;
    BookingStatus status;



    Booking(int id, std::string userId, int64_t userNumber, std::tm startTime, int sumUsers, std::string description, BookingStatus status) : id(id), userId(userId), userNumber(userNumber), startTime(startTime), sumUsers(sumUsers), description(description), status(status) {}

    Json::Value toJson() const {
        std::ostringstream oss;
        oss << std::put_time(&startTime, "%Y-%m-%d %H:%M");

        Json::Value ret;
        ret["id"] = id;
        ret["userNumber"] = static_cast<Json::Int64>(userNumber);
        ret["startTime"] = oss.str();
        ret["sumUsers"] = sumUsers;
        ret["description"] = description;
        ret["status"] = static_cast<int>(status);
        return ret;
    }
};