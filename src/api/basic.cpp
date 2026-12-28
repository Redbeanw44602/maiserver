// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#include "api/basic.h"

#include "config.h"
#include "log.h"
#include "service/aimetoken.h"
#include "service/maimai-dx/home/home.h"
#include "service/maimai-dx/home/rating_target_music.h"
#include "service/maimai-dx/record/music_detail.h"
#include "service/maimai-dx/record/playlog_detail.h"
#include "service/maimai-dx/record/record.h"
#include "service/maimai-dx/reverse_proxy.h"
#include "service/maimai-dx/session.h"
#include "service/qrcode.h"

using namespace mai::service;

namespace mai::api {

namespace {

#define HTTP_API_CHECK_UIN                                                     \
    HttpResponder response(*response_);                                        \
    if (g_uin == 0) {                                                          \
        response(MaiError::WECHAT_NOT_LOGGED_IN);                              \
    }

#define HTTP_API(endpoint, backend)                                            \
    server_.resource["/api/v1" endpoint]["GET"] =                              \
        [](std::shared_ptr<HttpServer::Response> response_,                    \
           std::shared_ptr<HttpServer::Request>  request_) {                   \
            HTTP_API_CHECK_UIN                                                 \
            session::ScopedRequestOrigin origin_guard(                         \
                util::extract_request_origin(*request_)                        \
            );                                                                 \
            response(backend());                                               \
        }

#define HTTP_API_A(endpoint, backend)                                          \
    server_.resource["/api/v1" endpoint]["GET"] =                              \
        [](std::shared_ptr<HttpServer::Response> response_,                    \
           std::shared_ptr<HttpServer::Request>  request_) {                   \
            HTTP_API_CHECK_UIN                                                 \
            session::ScopedRequestOrigin origin_guard(                         \
                util::extract_request_origin(*request_)                        \
            );                                                                 \
            response(backend(request_->parse_query_string()));                 \
        }

using QueryArgs = SimpleWeb::CaseInsensitiveMultimap const&;

std::expected<RecordDetail, MaiError>
adapter__get_record_detail(QueryArgs args) {
    auto id = args.find("id");

    return id != args.end() ? get_record_detail(id->second)
                            : std::unexpected(MaiError::MISSING_REQUIRED_ARG);
}

std::expected<RecentPlayRecordExtraInfo, MaiError>
adapter__get_recent_player_record_detail(QueryArgs args) {
    auto id = args.find("id");

    return id != args.end() ? get_recent_play_record_detail(id->second)
                            : std::unexpected(MaiError::MISSING_REQUIRED_ARG);
}


} // namespace

BasicAPI::BasicAPI(std::string address, uint16_t port) {
    using namespace std::placeholders;

    server_.config.address          = std::move(address);
    server_.config.port             = port;
    server_.config.thread_pool_size = 8;
    server_.default_resource["GET"] = [](auto response, auto _) {
        return response->write(SimpleWeb::StatusCode::client_error_not_found);
    };

    // clang-format off
    HTTP_API("/auth/qrcode", request_qrcode);
    HTTP_API("/auth/aimetoken/maimai-dx", get_aimetoken_maimai_dx);
    HTTP_API("/auth/aimetoken/chunithm", get_aimetoken_chunithm);
    HTTP_API("/maimai-dx/player/info", get_player_information);
    HTTP_API("/maimai-dx/player/rating", get_rating_detail);
    HTTP_API("/maimai-dx/player/recent", get_recent_play_records);
    HTTP_API_A("/maimai-dx/player/recent/detail", adapter__get_recent_player_record_detail);
    HTTP_API_A("/maimai-dx/player/record/music", adapter__get_record_detail);
    // clang-format on

    register_reverse_proxy(server_);
    session::init_offload();
}

BasicAPI::~BasicAPI() { stop_server(); }

void BasicAPI::start_server() {
    std::lock_guard lock(mutex_);

    if (thread_.joinable()) {
        return DBG("warning! BasicAPI server has already started");
    }

    thread_ = std::thread([this]() {
        std::println(
            "Starting to listen on {}:{} ...",
            server_.config.address,
            server_.config.port
        );
        server_.start();
    });
}

void BasicAPI::stop_server() {
    std::lock_guard lock(mutex_);

    server_.stop();
    if (thread_.joinable()) {
        thread_.join();
    }
}

void BasicAPI::upgradable(WsServer& ws_server) {
    server_.on_upgrade = [&ws_server](
                             std::unique_ptr<SimpleWeb::HTTP>&    socket_,
                             std::shared_ptr<HttpServer::Request> request_
                         ) {
        auto connection =
            std::make_shared<WsServer::Connection>(std::move(socket_));
        connection->method       = std::move(request_->method);
        connection->path         = std::move(request_->path);
        connection->query_string = std::move(request_->query_string);
        connection->http_version = std::move(request_->http_version);
        connection->header       = std::move(request_->header);
        ws_server.upgrade(connection);
    };
}

} // namespace mai::api
