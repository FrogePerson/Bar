#pragma once
#include <drogon/drogon.h>

class DumpController : public drogon::HttpController< DumpController>
{
public:
	METHOD_LIST_BEGIN
		ADD_METHOD_TO(DumpController::getAllDumps, "/api/admin/dumps", drogon::Get);
		ADD_METHOD_TO(DumpController::makeDump, "/api/admin/makeDump", drogon::Post);
		ADD_METHOD_TO(DumpController::applyDump, "/api/admin/applydump", drogon::Post);
		ADD_METHOD_TO(DumpController::deleteDump, "/api/admin/dumps", drogon::Delete);
		ADD_METHOD_TO(DumpController::getFromServer, "/api/admin/getFromServer", drogon::Get);
		ADD_METHOD_TO(DumpController::loadFromServer, "/api/admin/loadFromServer", drogon::Post);
		ADD_METHOD_TO(DumpController::loadFromBrowser, "/api/admin/loadFromBrowser", drogon::Post);
		ADD_METHOD_TO(DumpController::downloadDump, "/api/admin/downloadDump", drogon::Get);
	METHOD_LIST_END

	void getAllDumps(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//Возвращаем список дампов из бд
	
	void makeDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//создаем дамп после чего записываем информацию о нем в бд

	void applyDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//применяем текущий дамп и меняем поле статус у него в бд при этом важно перенести полностю в него текущую таблицу дампы

	void deleteDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//удаляем дамп физически после чего удаляем запись из бд

	void getFromServer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// Смотрим в папку дампов + смотрим в бд, если дамп есть в папке, но нет в бд, выводим в список на фронт

	void loadFromServer(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// записываем в бд инфу о дампе (дамп попадает в категорию доступные и не применяется)

	void loadFromBrowser(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// Загружаем с формы в браузере, записываем в бд  (дамп попадает в категорию доступные и не применяется)

	void downloadDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// загружает выбранный из категории "доступные" на пк через браузер

private:
	static inline int lastDumpDate_ = 0;
	static inline int dumpCounter_ = 0;

	static int getDate();
	static bool isValidSqlFilename(const std::string& name);
};