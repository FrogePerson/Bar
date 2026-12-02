#pragma once
#include <drogon/HttpController.h>

class BookingController : public drogon::HttpController<BookingController> {
public:
	METHOD_LIST_BEGIN
		ADD_METHOD_TO(BookingController::getAllBookings, "/api/admin/booking", drogon::Get);
		ADD_METHOD_TO(BookingController::udateBooking, "/api/admin/booking", drogon::Put);
		ADD_METHOD_TO(BookingController::deleteBooking, "/api/admin/booking", drogon::Delete);
		ADD_METHOD_TO(BookingController::conformBooking, "/api/admin/booking", drogon::Post);

		ADD_METHOD_TO(BookingController::addBooking, "/api/booking", drogon::Post);
		ADD_METHOD_TO(BookingController::cancelBooking, "/api/booking", drogon::Delete);
		ADD_METHOD_TO(BookingController::getMyBooking, "/api/booking", drogon::Get);
	METHOD_LIST_END

	void getAllBookings(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// возвращает все брони из бд вызывается при заходе на страницу

	void udateBooking(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// проходит по всем бронированиям и удаляет устаревшие (устаревшее - бронь началась болеее 12 часов назад. вызывается рвньше getAllBookings при заходе на страницу

	void deleteBooking(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// удаляет бронь из бд

	void conformBooking(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// подтверждает бронь


	void addBooking(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//добавляет бронирование из формы в бд

	void cancelBooking(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);//пользователь может отменить бронирование сам, тогда статус "отменено"

	void getMyBooking(const drogon::HttpRequestPtr& req, std::function<void(const drogon::HttpResponsePtr&)>&& callback);// дает пользователю информацию о его бронировани из бд 

};