#include "DumpController.h"
#include "DumpRepository.h"

#include <cstdlib>
#include <ctime>
#include <filesystem>

namespace fs = std::filesystem;

static const std::string kBackupDir = "/app/backups";

void DumpController::getAllDumps(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto dumps = DumpRepository::selectAllDumps();
        Json::Value arr(Json::arrayValue);
        for (const auto& d : dumps) {
            arr.append(d.toJson());
        }
        callback(drogon::HttpResponse::newHttpJsonResponse(arr));
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getAllDumps: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void DumpController::makeDump(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        fs::create_directories(kBackupDir);

        std::time_t now = std::time(nullptr);
        std::tm tmBuf{};
#ifdef _WIN32
        localtime_s(&tmBuf, &now);
#else
        localtime_r(&now, &tmBuf);
#endif
        int today = (tmBuf.tm_year + 1900) * 10000 + (tmBuf.tm_mon + 1) * 100 + tmBuf.tm_mday;

        if (today == lastDumpDate_) {
            dumpCounter_++;
        }
        else {
            lastDumpDate_ = today;
            dumpCounter_ = 0;
        }

        std::string filename = "DBDump" + std::to_string(today) + "ver" + std::to_string(dumpCounter_) + ".sql";
        std::string fullPath = kBackupDir + "/" + filename;

        std::string cmd =
            "pg_dump --clean --if-exists --exclude-table=dumps --exclude-table=dumps_id_seq -f \"" + fullPath + "\"";

        if (std::system(cmd.c_str()) != 0) {
            LOG_ERROR << "pg_dump failed for " << fullPath;
            std::error_code ec;
            fs::remove(fullPath, ec);
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        Dump newDump(0, filename, false, today);
        DumpRepository::addDump(newDump);

        auto resp = drogon::HttpResponse::newHttpJsonResponse(newDump.toJson());
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in makeDump: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void DumpController::applyDump(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        if (!json) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        std::optional<Dump> target;
        auto dumps = DumpRepository::selectAllDumps();
        for (const auto& d : dumps) {
            if ((json->isMember("id") && d.id == (*json)["id"].asInt()) ||
                (json->isMember("name") && d.name == (*json)["name"].asString())) {
                target = d;
                break;
            }
        }

        if (!target.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        std::string fullPath = kBackupDir + "/" + target->name;
        if (target->name.find('/') != std::string::npos ||
            target->name.find("..") != std::string::npos ||
            !fs::exists(fullPath)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        std::string cmd = "psql -v ON_ERROR_STOP=1 --single-transaction -f \"" + fullPath + "\"";
        if (std::system(cmd.c_str()) != 0) {
            LOG_ERROR << "psql restore failed for " << fullPath;
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            callback(resp);
            return;
        }

        target->status = true;
        DumpRepository::updateDump(*target);

        callback(drogon::HttpResponse::newHttpJsonResponse(target->toJson()));
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in applyDump: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void DumpController::deleteDump(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        auto json = req->getJsonObject();
        std::string idParam = req->getParameter("id");

        std::optional<Dump> target;
        auto dumps = DumpRepository::selectAllDumps();
        for (const auto& d : dumps) {
            if ((json && json->isMember("id") && d.id == (*json)["id"].asInt()) ||
                (json && json->isMember("name") && d.name == (*json)["name"].asString()) ||
                (!idParam.empty() && d.id == std::stoi(idParam))) {
                target = d;
                break;
            }
        }

        if (!target.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            callback(resp);
            return;
        }

        std::error_code ec;
        fs::remove(kBackupDir + "/" + target->name, ec);

        DumpRepository::deleteDump(*target);

        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k200OK);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in deleteDump: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}