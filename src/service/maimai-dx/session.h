// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#pragma once

#include <cpr/cpr.h>

#include "error.h"
#include "log.h"

namespace mai::service::session {

namespace detail {

void set_defaults(cpr::Session& session);

} // namespace detail

using cpr_method_t = decltype(&cpr::Session::Get);

void init_offload();

class ScopedRequestOrigin {
public:
    explicit ScopedRequestOrigin(std::string origin);
    ~ScopedRequestOrigin();

    ScopedRequestOrigin(const ScopedRequestOrigin&)            = delete;
    ScopedRequestOrigin& operator=(const ScopedRequestOrigin&) = delete;

private:
    std::string previous_;
};

std::string rewrite_api_resource_url(std::string url);

template <typename... Options>
void request_later(cpr::Session& session, Options&&... opts) {
    detail::set_defaults(session);
    cpr::priv::set_option(session, std::forward<Options>(opts)...);
}

cpr::Response request(cpr_method_t method, cpr::Session& session);

template <typename... Options>
cpr::Response request(cpr_method_t method, Options&&... opts) {
    cpr::Session session;
    request_later(session, std::forward<Options>(opts)...);
    return request(method, session);
}

/* Utility Function:
 * GET the resource and return the response body. */
template <typename... Options>
std::expected<std::string, MaiError> get_text(Options&&... opts) {
    auto response = request(&cpr::Session::Get, std::forward<Options>(opts)...);
    if (response.status_code != 200) {
        DBG("get text failed with status code: {}", response.status_code);
        return std::unexpected(MaiError::EXPECT_OK);
    }
    return response.text;
}

} // namespace mai::service::session
