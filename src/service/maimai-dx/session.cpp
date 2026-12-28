// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#include "service/maimai-dx/session.h"
#include "config.h"
#include "log.h"
#include "service/aimetoken.h"
#include "service/maimai-dx/helper.h"

namespace mai::service::session {

namespace {

static std::mutex   mutex_;
static cpr::Cookies cookies_;
static uint64_t     cookie_version_ = 0;

static thread_local cpr::ConnectionPool pool_;

void update_cookies(cpr::Cookies&& cookies) {
    if (++cookie_version_ == 0) cookie_version_ = 1;
    DBG("cookie updated: {}", cookie_version_);
    cookies_        = std::move(cookies);
    cookies_.encode = false;
    for ([[maybe_unused]] const auto& cookie : cookies_) {
        DBV("UPDATE COOKIE: '{}': '{}'", cookie.GetName(), cookie.GetValue());
    }
}

std::expected<void, MaiError> login() {
    auto token = get_aimetoken_maimai_dx();
    if (!token) {
        return std::unexpected(token.error());
    }
    auto response = cpr::Get(
        cpr::Url{token->url},
        cpr::Redirect{false},
#if MAI_LOG_VERBOSE
        cpr::Verbose{true},
#endif
        pool_,
        BROWSER_USER_AGENT
    );
    if (!response.header.contains("location")) {
        return std::unexpected(MaiError::EXPECT_REDIRECT);
    }
    DBG("login result: {}", response.text);
    if (!response.text.contains("login={\"errorID\":0,")) {
        return std::unexpected(MaiError::FAILED_TO_LOGIN_TO_MAIMAI_DX_NET);
    }
    update_cookies(std::move(response.cookies));
    return {};
}

uint64_t apply_cookies(cpr::Session& session) {
    std::lock_guard lock(mutex_);
    if (!std::any_of(cookies_.begin(), cookies_.end(), [](const auto& cookie) {
            return cookie.GetName() == "friendCodeList";
        })) {
        DBG("session invalid, trying to login...");
        auto result = login();
        if (!result) {
            DBG("login failed, error: {}", to_string(result.error()));
            return 0;
        }
    }
    // Copied; libcpr internally encodes and sets CURLOPT_COOKIE.
    session.SetCookies(cookies_);
    return cookie_version_;
}

bool is_invalid_session_url(std::string_view url) {
    url = url.substr(0, url.find_first_of("?#"));
    return url.ends_with("/maimai-mobile/error/")
        || url.ends_with("/maimai-mobile/logout/");
}

bool is_invalid_session(const cpr::Response& response) {
    if (response.redirect_count > 0
        && is_invalid_session_url(response.url.str())) {
        return true;
    }
    if (response.status_code >= 300 && response.status_code < 400) {
        if (auto it = response.header.find("location");
            it != response.header.end()) {
            return is_invalid_session_url(it->second);
        }
    }
    return false;
}

bool is_idempotent_method(cpr_method_t method) {
    return method == &cpr::Session::Get || method == &cpr::Session::Head
        || method == &cpr::Session::Options || method == &cpr::Session::Put
        || method == &cpr::Session::Delete;
}

void invalidate_cookies(uint64_t version) {
    std::lock_guard lock(mutex_);
    // A concurrent request may already have refreshed the cookies.
    if (version != cookie_version_) return;

    DBG("invalid session detected, reset cookies");
    update_cookies(cpr::Cookies{});
}

} // namespace

void detail::set_defaults(cpr::Session& session) {
    session.SetUserAgent(BROWSER_USER_AGENT);
    session.SetConnectionPool(pool_);
#if MAI_LOG_VERBOSE
    session.SetVerbose(cpr::Verbose{true});
#endif
}

cpr::Response request(cpr_method_t method, cpr::Session& session) {
    if (!method) {
        DBG("warning! method is nullptr");
        return {};
    }

    auto version  = apply_cookies(session);
    auto response = (session.*method)();
    // Skip retry if login already failed, session is valid, or the request
    // itself targeted an error/logout page.
    if (!version || !is_invalid_session(response)
        || is_invalid_session_url(session.GetFullRequestUrl())) {
        return response;
    }

    invalidate_cookies(version);
    if (!g_retry_once_more || !is_idempotent_method(method)) return response;

    DBG("request failed, retry once more...");
    version = apply_cookies(session);
    if (!version) return response;

    return (session.*method)();
}

} // namespace mai::service::session
