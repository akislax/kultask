#pragma once
#include <libpq-fe.h>
#include <QHttpServerResponse>
#include <QJsonObject>
#include <string>

class QHttpServer;
class QHttpServerRequest;

constexpr int maxBodySize = 65536;

QHttpServerResponse jsonResponse(const QJsonObject &body, QHttpServerResponse::StatusCode status = QHttpServerResponse::StatusCode::Ok);
bool readObject(const QHttpServerRequest &request, QJsonObject &object);
int sessionUser(const QHttpServerRequest &request);
bool addAuthRoutes(QHttpServer &server, PGconn *db);
