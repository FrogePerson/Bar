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
	METHOD_LIST_END

	void getAllDumps(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//Возвращаем список дампов из бд
	
	void makeDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//создаем дамп после чего записываем информацию о нем в бд

	void applyDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//применяем текущий дамп и меняем поле статус у него в бд при этом важно перенести полностю в него текущую таблицу дампы

	void deleteDump(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//удаляем дамп физически после чего удаляем запись из бд

private:
	static inline int lastDumpDate_ = 0;
	static inline int dumpCounter_ = 0;
};