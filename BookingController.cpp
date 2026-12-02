#include "BookingController.h"
#include "BookingRepository.h"
#include <cctype>
#include <drogon/utils/Utilities.h>
#include <iomanip>
#include <sstream>

namespace {
    // Вытаскивает цифры из телефона ("+7 (999) 123-45-67" -> 79991234567)
    bool parsePhoneToInt64(const std::string& raw, int64_t& out) {
        std::string digits;
        digits.reserve(raw.size());
        for (unsigned char c : raw) {
            if (std::isdigit(c)) digits.push_back(static_cast<char>(c));
        }
        if (digits.size() < 10 || digits.size() > 15) {
            return false;
        }
        // Если ввели 8999..., приводим к 7999...
        if (digits.size() == 11 && digits[0] == '8') {
            digits[0] = '7';
        }
        try {
            out = std::stoll(digits);
            return true;
        }
        catch (...) {
            return false;
        }
    }

    bool parseDateAndTime(const std::string& dateStr, const std::string& timeStr, std::tm& out) {
        out = std::tm{};
        std::istringstream iss(dateStr + " " + timeStr);
        iss >> std::get_time(&out, "%Y-%m-%d %H:%M");
        return !iss.fail();
    }

    std::string trim(const std::string& s) {
        const auto start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        const auto end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }
} // namespace

void BookingController::addBooking(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json ||
            !json->isMember("phone") || !(*json)["phone"].isString() ||
            !json->isMember("date") || !(*json)["date"].isString() ||
            !json->isMember("time") || !(*json)["time"].isString() ||
            !json->isMember("persons")) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Заполните все обязательные поля");
            callback(resp);
            return;
        }

        int64_t phoneNum = 0;
        if (!parsePhoneToInt64((*json)["phone"].asString(), phoneNum)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный номер телефона");
            callback(resp);
            return;
        }

        std::tm startTime{};
        if (!parseDateAndTime((*json)["date"].asString(), (*json)["time"].asString(), startTime)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректная дата или время");
            callback(resp);
            return;
        }

        int sumUsers = 0;
        try {
            sumUsers = (*json)["persons"].isInt()
                ? (*json)["persons"].asInt()
                : std::stoi((*json)["persons"].asString());
        }
        catch (...) {
            sumUsers = 0;
        }

        if (sumUsers < 1 || sumUsers > 20) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Количество гостей должно быть от 1 до 20");
            callback(resp);
            return;
        }

        std::string name = (json->isMember("name") && (*json)["name"].isString())
            ? trim((*json)["name"].asString())
            : "";
        std::string extraDesc = (json->isMember("description") && (*json)["description"].isString())
            ? trim((*json)["description"].asString())
            : "";

        std::string description;
        if (!name.empty() && !extraDesc.empty()) {
            description = name + " - " + extraDesc;
        }
        else {
            description = !name.empty() ? name : extraDesc;
        }
        if (description.size() > 500) {
            description.resize(500);
        }

        std::string userId = req->getCookie("bar_voter_id");
        bool needNewCookie = false;
        if (userId.empty() || userId.size() > 64) {
            userId = drogon::utils::getUuid();
            needNewCookie = true;
        }

        // Не даём создать дубль, если у гостя уже есть активная бронь
        auto existing = BookingRepository::SelectBookingByUserId(userId);
        if (existing.has_value() &&
            (existing->status == BookingStatus::created || existing->status == BookingStatus::conformed)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k409Conflict);
            resp->setBody("У вас уже есть активное бронирование");
            callback(resp);
            return;
        }

        Booking newBooking(0, userId, phoneNum, startTime, sumUsers, description, BookingStatus::created);
        if (!BookingRepository::InsertBooking(newBooking)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        auto saved = BookingRepository::SelectBookingByUserId(userId);
        auto resp = drogon::HttpResponse::newHttpJsonResponse(
            saved.has_value() ? saved->toJson() : newBooking.toJson()
        );
        resp->setStatusCode(drogon::k201Created);

        if (needNewCookie) {
            drogon::Cookie cookie("bar_voter_id", userId);
            cookie.setPath("/");
            cookie.setMaxAge(60 * 60 * 24 * 365);
            cookie.setHttpOnly(true);
            cookie.setSameSite(drogon::Cookie::SameSite::kLax);
            //cookie.setSecure(true); // На локальном http:// закомментируй
            resp->addCookie(cookie);
        }

        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in addBooking: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in addBooking: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void BookingController::cancelBooking(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string userId = req->getCookie("bar_voter_id");
        if (userId.empty() || userId.size() > 64) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Бронирование не найдено");
            callback(resp);
            return;
        }

        auto bookingOpt = BookingRepository::SelectBookingByUserId(userId);
        if (!bookingOpt.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Бронирование не найдено");
            callback(resp);
            return;
        }

        Booking booking = *bookingOpt;
        if (booking.status == BookingStatus::canceledByUser ||
            booking.status == BookingStatus::canceledByAdmin) {
            callback(drogon::HttpResponse::newHttpJsonResponse(booking.toJson()));
            return;
        }

        booking.status = BookingStatus::canceledByUser;
        if (!BookingRepository::UpdateBooking(booking)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(booking.toJson()));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in cancelBooking: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in cancelBooking: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void BookingController::getMyBooking(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        std::string userId = req->getCookie("bar_voter_id");
        if (userId.empty() || userId.size() > 64) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        auto bookingOpt = BookingRepository::SelectBookingByUserId(userId);
        if (!bookingOpt.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(bookingOpt->toJson()));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getMyBooking: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getMyBooking: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

// admin

namespace {
    // Извлекает id брони из JSON-тела {"id": 5} или из query-параметра ?id=5
    bool extractBookingId(const drogon::HttpRequestPtr& req, int& outId) {
        auto json = req->getJsonObject();
        if (json && json->isMember("id") && (*json)["id"].isInt()) {
            outId = (*json)["id"].asInt();
            return outId > 0;
        }

        std::string idParam = req->getParameter("id");
        if (!idParam.empty()) {
            try {
                outId = std::stoi(idParam);
                return outId > 0;
            }
            catch (...) {
                return false;
            }
        }
        return false;
    }
} // namespace

void BookingController::getAllBookings(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto bookings = BookingRepository::SelectAllBooking();
        Json::Value arr(Json::arrayValue);
        for (const auto& b : bookings) {
            arr.append(b.toJson());
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(arr));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in getAllBookings: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getAllBookings: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void BookingController::udateBooking(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto bookings = BookingRepository::SelectAllBooking();
        std::time_t now = std::time(nullptr);
        constexpr double kExpireSeconds = 12.0 * 3600.0;
        int deletedCount = 0;

        for (const auto& b : bookings) {
            std::tm tmCopy = b.startTime;
            tmCopy.tm_isdst = -1;
            std::time_t bookingEpoch = std::mktime(&tmCopy);

            if (bookingEpoch != -1 && std::difftime(now, bookingEpoch) > kExpireSeconds) {
                if (BookingRepository::DeleteBooking(b.id)) {
                    deletedCount++;
                }
            }
        }

        Json::Value ret;
        ret["deleted"] = deletedCount;
        callback(drogon::HttpResponse::newHttpJsonResponse(ret));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in udateBooking: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in udateBooking: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void BookingController::deleteBooking(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = 0;
        if (!extractBookingId(req, id)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный id бронирования");
            callback(resp);
            return;
        }

        if (!BookingRepository::DeleteBooking(id)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Бронирование не найдено");
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        resp->setBody("Бронирование удалено");
        callback(resp);
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in deleteBooking: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteBooking: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void BookingController::conformBooking(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        int id = 0;
        if (!extractBookingId(req, id)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректный id бронирования");
            callback(resp);
            return;
        }

        auto bookings = BookingRepository::SelectAllBooking();
        std::optional<Booking> target;
        for (const auto& b : bookings) {
            if (b.id == id) {
                target = b;
                break;
            }
        }

        if (!target.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Бронирование не найдено");
            callback(resp);
            return;
        }

        target->status = BookingStatus::conformed;
        if (!BookingRepository::UpdateBooking(*target)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(target->toJson()));
    }
    catch (const drogon::orm::DrogonDbException& e) {
        LOG_ERROR << "DB Error in conformBooking: " << e.base().what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in conformBooking: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}