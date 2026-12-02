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

int DumpController::getDate()
{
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
    return today;
}

bool DumpController::isValidSqlFilename(const std::string& name){
    if (name.empty() || name.size() > 128) return false;
    if (name.find('/') != std::string::npos ||
        name.find('\\') != std::string::npos ||
        name.find("..") != std::string::npos) {
        return false;
    }
    if (name.size() < 5 || name.compare(name.size() - 4, 4, ".sql") != 0) {
        return false;
    }
    return true;
}

void DumpController::makeDump(const drogon::HttpRequestPtr& req,
    std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
    try {
        fs::create_directories(kBackupDir);

        int today = getDate();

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

void DumpController::getFromServer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback){
    try {
        std::unordered_set<std::string> dbNames;
        for (const auto& d : DumpRepository::selectAllDumps()) {
            dbNames.insert(d.name);
        }

        std::vector<std::string> untrackedFiles;
        if (fs::exists(kBackupDir) && fs::is_directory(kBackupDir)) {
            for (const auto& entry : fs::directory_iterator(kBackupDir)) {
                if (!entry.is_regular_file()) continue;

                std::string filename = entry.path().filename().string();
                if (isValidSqlFilename(filename) && dbNames.find(filename) == dbNames.end()) {
                    untrackedFiles.push_back(std::move(filename));
                }
            }
        }

        std::sort(untrackedFiles.begin(), untrackedFiles.end());

        Json::Value arr(Json::arrayValue);
        for (const auto& name : untrackedFiles) {
            arr.append(name);
        }

        callback(drogon::HttpResponse::newHttpJsonResponse(arr));
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in getFromServer: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void DumpController::loadFromServer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback){
    try {
        auto json = req->getJsonObject();
        if (!json || !json->isMember("name") || !(*json)["name"].isString()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Не указано имя файла");
            callback(resp);
            return;
        }

        std::string filename = (*json)["name"].asString();
        if (!isValidSqlFilename(filename)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Некорректное имя файла (.sql)");
            callback(resp);
            return;
        }

        std::string fullPath = kBackupDir + "/" + filename;
        if (!fs::exists(fullPath) || !fs::is_regular_file(fullPath)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Файл не найден в папке дампов");
            callback(resp);
            return;
        }

        for (const auto& d : DumpRepository::selectAllDumps()) {
            if (d.name == filename) {
                auto resp = drogon::HttpResponse::newHttpResponse();
                resp->setStatusCode(drogon::k409Conflict);
                resp->setBody("Этот дамп уже зарегистрирован в БД");
                callback(resp);
                return;
            }
        }

        int today = getDate();
        Dump newDump(0, filename, false, today);
        DumpRepository::addDump(newDump);

        auto resp = drogon::HttpResponse::newHttpJsonResponse(newDump.toJson());
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in loadFromServer: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void DumpController::loadFromBrowser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback){
    try {
        drogon::MultiPartParser fileUpload;
        if (fileUpload.parse(req) != 0 || fileUpload.getFiles().empty()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Файл дампа не передан");
            callback(resp);
            return;
        }

        const auto& file = fileUpload.getFiles()[0];
        std::string filename = fs::path(file.getFileName()).filename().string();

        if (!isValidSqlFilename(filename)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Разрешены только файлы .sql с корректным именем");
            callback(resp);
            return;
        }

        fs::create_directories(kBackupDir);
        std::string fullPath = kBackupDir + "/" + filename;

        if (fs::exists(fullPath)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k409Conflict);
            resp->setBody("Файл с таким именем уже есть на сервере");
            callback(resp);
            return;
        }

        for (const auto& d : DumpRepository::selectAllDumps()) {
            if (d.name == filename) {
                auto resp = drogon::HttpResponse::newHttpResponse();
                resp->setStatusCode(drogon::k409Conflict);
                resp->setBody("Запись с таким именем уже есть в БД");
                callback(resp);
                return;
            }
        }

        if (file.saveAs(fullPath) != 0) {
            LOG_ERROR << "Failed to save uploaded dump to " << fullPath;
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k500InternalServerError);
            resp->setBody("Не удалось сохранить файл на диск");
            callback(resp);
            return;
        }

        Dump newDump(0, filename, false, getDate());
        DumpRepository::addDump(newDump);

        auto resp = drogon::HttpResponse::newHttpJsonResponse(newDump.toJson());
        resp->setStatusCode(drogon::k201Created);
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in loadFromBrowser: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}

void DumpController::downloadDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback){
    try {
        std::string idParam = req->getParameter("id");
        std::string nameParam = req->getParameter("name");

        if (idParam.empty() && nameParam.empty()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            resp->setBody("Не указан id или name дампа");
            callback(resp);
            return;
        }

        int targetId = -1;
        if (!idParam.empty()) {
            try {
                targetId = std::stoi(idParam);
            }
            catch (...) {
                auto resp = drogon::HttpResponse::newHttpResponse();
                resp->setStatusCode(drogon::k400BadRequest);
                resp->setBody("Некорректный id");
                callback(resp);
                return;
            }
        }

        std::optional<Dump> target;
        auto dumps = DumpRepository::selectAllDumps();
        for (const auto& d : dumps) {
            if ((targetId != -1 && d.id == targetId) ||
                (!nameParam.empty() && d.name == nameParam)) {
                target = d;
                break;
            }
        }

        if (!target.has_value()) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Дамп не найден в БД");
            callback(resp);
            return;
        }

        if (!isValidSqlFilename(target->name)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }

        std::string fullPath = kBackupDir + "/" + target->name;
        if (!fs::exists(fullPath) || !fs::is_regular_file(fullPath)) {
            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k404NotFound);
            resp->setBody("Файл дампа отсутствует на диске");
            callback(resp);
            return;
        }

        auto resp = drogon::HttpResponse::newFileResponse(
            fullPath,
            target->name,
            drogon::CT_APPLICATION_OCTET_STREAM
        );
        callback(resp);
    }
    catch (const std::exception& e) {
        LOG_ERROR << "Error in downloadDump: " << e.what();
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k500InternalServerError);
        callback(resp);
    }
}


