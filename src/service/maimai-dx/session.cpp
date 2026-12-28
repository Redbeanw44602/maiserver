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
static thread_local std::string         request_origin_;

struct OffloadState {
    std::mutex                      mutex;
    std::shared_future<std::string> website_future;
    std::string                     resolved_website;
    bool                            resolved = false;
};

static OffloadState offload_;

// Non-nimg blacklist: images containing localized text that differs across
// CN / JP / ENG websites. Paths are relative to url::ORIGIN.
constexpr std::string_view NON_NIMG_BLACKLIST_PREFIXES[] = {
    "/maimai-mobile/img/btn_",
    "/maimai-mobile/img/diff_",
    "/maimai-mobile/img/logo",
    "/maimai-mobile/img/map_",
    "/maimai-mobile/img/menu_",
    "/maimai-mobile/img/rating_",
    "/maimai-mobile/img/tab_",
    "/maimai-mobile/img/title_",
    "/maimai-mobile/img/back_music_level.png",
    "/maimai-mobile/img/collection_setting.png",
    "/maimai-mobile/img/icon_leader.png",
    "/maimai-mobile/img/icon_life.png",
    "/maimai-mobile/img/icon_perfectchallenge.png",
    "/maimai-mobile/img/music_dx.png",
    "/maimai-mobile/img/music_standard.png",
    "/maimai-mobile/img/circle/festa/tab/FST_Tab_",
    "/maimai-mobile/img/class/icon_class_cp_count.png",
    "/maimai-mobile/img/class/icon_class_current.png",
    "/maimai-mobile/img/course/course_rank_",
    "/maimai-mobile/img/intimate/intimateup_base.png",
    "/maimai-mobile/img/mission/mission_",
    "/maimai-mobile/img/playlog/deluxscore.png",
    "/maimai-mobile/img/stampcard/name_plate_",
    "/maimai-mobile/img/stampcard/complete.png",
};

// maimaidx.jp sends an incomplete TLS certificate chain without its
// intermediate CA (GlobalSign GCC R46 OV TLS CA 2025, valid until 2029-06-23).
// Source: http://secure.globalsign.com/cacert/gsgccr46ovtlsca2025.crt
//
// Note: libcpr's Session::SetSslOptions passes options.ca_buffer.c_str()
// directly to CURLOPT_SSL_CTX_DATA without copying the string, while libcurl
// only reads it later during the TLS handshake. Passing a temporary SslOptions
// would cause a use-after-free, so this object must outlive the request.
static const auto MAIMAI_DX_JP_SSL_OPTIONS = cpr::Ssl(cpr::ssl::CaBuffer{R"(
-----BEGIN CERTIFICATE-----
MIIFfDCCA2SgAwIBAgIRAIRDWJCDb2c5QYLLnJpdyZ8wDQYJKoZIhvcNAQELBQAw
RjELMAkGA1UEBhMCQkUxGTAXBgNVBAoTEEdsb2JhbFNpZ24gbnYtc2ExHDAaBgNV
BAMTE0dsb2JhbFNpZ24gUm9vdCBSNDYwHhcNMjUwOTE3MDI1NTU2WhcNMjkwNjIz
MDAwMDAwWjBUMQswCQYDVQQGEwJCRTEZMBcGA1UEChMQR2xvYmFsU2lnbiBudi1z
YTEqMCgGA1UEAxMhR2xvYmFsU2lnbiBHQ0MgUjQ2IE9WIFRMUyBDQSAyMDI1MIIB
IjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEA1JyrGiv+210Lw4LTp9qxx9WC
o6w8HnxcTKr5XwR6WwtKidGXriLqGXtBINGTi4HUZ1Vl3FUIvscLwNcq2DRLwjWs
cYFNClVnuSw4CtwAcfa7Iltz+0FmFeh/KOWv5BfgCxAo9FaeXRG725b2eedo/7fb
0zBc6M/XcfQREVteZ6GovnLE96+T8RzRImvX38Y8vZoulp/XWv3p09C1pgp/53+1
itDl7xbrM4sglGNkeJ5LBN2dOR1sqWCMZ/V4a4cPQwopBtZis1vVh7/k4S6Ysgk0
CTi5vei0RSEIhxoFk48BHSXzTA4FJxqjfauYCZ4M5tmZ/R5VgXOZ4Ck/PifnXQID
AQABo4IBVTCCAVEwDgYDVR0PAQH/BAQDAgGGMBMGA1UdJQQMMAoGCCsGAQUFBwMB
MBIGA1UdEwEB/wQIMAYBAf8CAQAwHQYDVR0OBBYEFGl0Pq/DWwGVSe4UQVqT+rEw
mNqiMB8GA1UdIwQYMBaAFANcq3OBh6jMsKbVlOI2lkn/BZksMHsGCCsGAQUFBwEB
BG8wbTAuBggrBgEFBQcwAYYiaHR0cDovL29jc3AuZ2xvYmFsc2lnbi5jb20vcm9v
dHI0NjA7BggrBgEFBQcwAoYvaHR0cDovL3NlY3VyZS5nbG9iYWxzaWduLmNvbS9j
YWNlcnQvcm9vdHI0Ni5jcnQwNgYDVR0fBC8wLTAroCmgJ4YlaHR0cDovL2NybC5n
bG9iYWxzaWduLmNvbS9yb290cjQ2LmNybDAhBgNVHSAEGjAYMAgGBmeBDAECAjAM
BgorBgEEAaAyCgECMA0GCSqGSIb3DQEBCwUAA4ICAQBEUTiKxe5jEintARUvLBm9
qWZtGiOSV9E+3bntbFFBDBAroqwB6Cj53Zp/W08HwgxaPXdkVaRNYHB/eAatEtSm
1ldtoorfPc+mVlzbwCwfbpIs2uqW5rF78ne37qy2o+iVnJptq9AzPnlC03+zhhB9
JwmjUXVtPuqQZ96tFl0fAT77xGSLzCO8yfEDrxCqdWz2wneShSbCCsC15JB07OgO
StE+MsVBkwe5+PNzAlAr8NZ6f8mzeY/FzaBzlhYw5+c1yyzXJqp+gjRXWrLpD3Ho
hGOvIXIvCBnyVrYI/HPe6DR5w7oteui9Rt0xfUUudaTkt0iz7fc23eGboZ+bpvgT
gbd/kYK6JOrxawMyfBYxrR5zDHIJX0Mws99DNgACKBUfFadKAfwFw0+0airY5WAI
Xs8yhCb5XGwyzVpcB30BrQbWtqdI0PoE9usNvNbH3YFGfuS8oRmAJEgUUQnwOoGK
jMWtHacw0n8QESdRM274LJvLd9nwawYU4svJpf06FtKPqGH3nXefL741NO9KzDAG
PM11YScyJVfYdBDXFM86HU1fBGTKlkLcG/qMJxOqppY4wydRI3koSH6A78nO2QaJ
yqjTOQyCNHaSlmGjdiOvhJ8y1PiazHnuvWBx6z+7JJF2ukqqfjlSARwyfkfnRUIY
la7ZYEqcc56eoPAiElhvrg==
-----END CERTIFICATE-----
)"});

std::optional<uint64_t> probe_website(std::string_view site) {
    cpr::Session probe;
    probe.SetUserAgent(BROWSER_USER_AGENT);
    probe.SetUrl(
        cpr::Url{std::format("{}{}", site, MAIMAI_DX_OFFLOAD_PROBE_PATH)}
    );
    probe.SetRedirect(cpr::Redirect{false});
    probe.SetTimeout(cpr::Timeout{OFFLOAD_PROBE_TIMEOUT_MS});
#if MAI_LOG_VERBOSE
    probe.SetVerbose(cpr::Verbose{true});
#endif
    if (site == MAIMAI_DX_OFFLOAD_WEBSITE_JP) {
        probe.SetSslOptions(MAIMAI_DX_JP_SSL_OPTIONS);
    }

    auto resp       = probe.Get();
    auto elapsed_ms = static_cast<uint64_t>(resp.elapsed * 1000);
    DBG("offload probe {} -> status={}, error={} '{}', elapsed={}ms",
        site,
        resp.status_code,
        static_cast<uint32_t>(resp.error.code),
        resp.error.message,
        elapsed_ms);
    if (resp.error.code == cpr::ErrorCode::OK && resp.status_code == 200) {
        return elapsed_ms;
    }
    return std::nullopt;
}

std::string get_offload_website() {
    if (!g_offload_config.enabled) return {};

    std::shared_future<std::string> future;
    {
        std::lock_guard lock(offload_.mutex);
        if (offload_.resolved) return offload_.resolved_website;
        future = offload_.website_future;
    }
    if (!future.valid()) return {};

    auto website = future.get();
    {
        std::lock_guard lock(offload_.mutex);
        if (!offload_.resolved) {
            offload_.resolved_website = website;
            offload_.resolved         = true;
        }
        return offload_.resolved_website;
    }
}

bool is_image_path(std::string_view lower_path) {
    constexpr std::string_view extensions[] = {
        ".png",
        ".jpg",
        ".jpeg",
        ".gif",
        ".webp",
        ".svg",
        ".ico",
    };
    return std::ranges::any_of(extensions, [&](auto ext) {
        return lower_path.ends_with(ext);
    });
}

bool is_localized_image(std::string_view path) {
    return std::ranges::any_of(NON_NIMG_BLACKLIST_PREFIXES, [&](auto prefix) {
        return path.starts_with(prefix);
    });
}

bool should_offload_url(std::string_view url) {
    constexpr auto origin = std::string_view(url::ORIGIN);
    if (!url.starts_with(origin) || url.size() <= origin.size()
        || url[origin.size()] != '/') {
        return false;
    }

    auto path       = util::string::url_path(url);
    auto lower_path = util::string::lower(std::string(path));
    if (lower_path.ends_with(".css")) {
        return g_offload_config.resources.css;
    }
    if (lower_path.ends_with(".js")) {
        return g_offload_config.resources.js;
    }
    if (is_image_path(lower_path)) {
        if (g_offload_config.resources.img) return true;
        if (g_offload_config.resources.nimg) {
            return !is_localized_image(path);
        }
    }
    return false;
}

bool should_offload_method(cpr_method_t method) {
    return method == &cpr::Session::Get || method == &cpr::Session::Head;
}

bool is_offload_response_ok(const cpr::Response& response) {
    if (response.error.code != cpr::ErrorCode::OK) return false;
    return response.status_code == 200 || response.status_code == 206
        || response.status_code == 304;
}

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
    auto path = util::string::url_path(url);
    return path.ends_with("/maimai-mobile/error/")
        || path.ends_with("/maimai-mobile/logout/");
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

std::optional<cpr::Response>
try_offload(cpr_method_t method, cpr::Session& session) {
    if (!g_offload_config.enabled || !should_offload_method(method)) {
        return std::nullopt;
    }

    auto original_url = session.GetFullRequestUrl();
    if (!should_offload_url(original_url)) return std::nullopt;

    auto website = get_offload_website();
    if (website.empty()) return std::nullopt;

    auto offload_url = std::format(
        "{}{}",
        website,
        util::string::remove_prefix_r(original_url, url::ORIGIN)
    );
    DBG("offloading request: {} -> {}", original_url, offload_url);

    auto original_headers = session.GetHeader();
    auto offload_headers  = original_headers;
    offload_headers.erase("referer");
    offload_headers.erase("origin");

    session.SetUrl(cpr::Url{offload_url});
    session.SetHeader(offload_headers);
    session.SetConnectTimeout(cpr::ConnectTimeout{OFFLOAD_CONNECT_TIMEOUT_MS});
    session.SetTimeout(cpr::Timeout{OFFLOAD_REQUEST_TIMEOUT_MS});
    if (website == MAIMAI_DX_OFFLOAD_WEBSITE_JP) {
        session.SetSslOptions(MAIMAI_DX_JP_SSL_OPTIONS);
    }

    auto response = (session.*method)();
    if (is_offload_response_ok(response) || !g_offload_config.fallback) {
        return response;
    }

    DBG("offload failed (status={}, error={} '{}'), falling back to {}",
        response.status_code,
        static_cast<uint32_t>(response.error.code),
        response.error.message,
        original_url);

    session.SetUrl(cpr::Url{original_url});
    session.SetHeader(original_headers);
    session.SetConnectTimeout(cpr::ConnectTimeout{0});
    session.SetTimeout(cpr::Timeout{0});
    return std::nullopt;
}

} // namespace

ScopedRequestOrigin::ScopedRequestOrigin(std::string origin)
: previous_(std::move(request_origin_)) {
    request_origin_ = std::move(origin);
}

ScopedRequestOrigin::~ScopedRequestOrigin() {
    request_origin_ = std::move(previous_);
}

void init_offload() {
    if (!g_offload_config.enabled) return;

    std::lock_guard lock(offload_.mutex);
    if (g_offload_config.website == "auto") {
        offload_.resolved = false;
        offload_.website_future =
            std::async(std::launch::async, []() -> std::string {
                auto jp_future = std::async(
                    std::launch::async,
                    probe_website,
                    MAIMAI_DX_OFFLOAD_WEBSITE_JP
                );
                auto eng_result = probe_website(MAIMAI_DX_OFFLOAD_WEBSITE_ENG);
                auto jp_result  = jp_future.get();

                std::string_view selected;
                uint64_t         latency;

                if (jp_result && eng_result) {
                    if (*jp_result <= *eng_result) {
                        selected = MAIMAI_DX_OFFLOAD_WEBSITE_JP;
                        latency  = *jp_result;
                    } else {
                        selected = MAIMAI_DX_OFFLOAD_WEBSITE_ENG;
                        latency  = *eng_result;
                    }
                } else if (jp_result) {
                    selected = MAIMAI_DX_OFFLOAD_WEBSITE_JP;
                    latency  = *jp_result;
                } else if (eng_result) {
                    selected = MAIMAI_DX_OFFLOAD_WEBSITE_ENG;
                    latency  = *eng_result;
                } else {
                    std::println(
                        "Failed to probe offload websites (jp/eng); "
                        "static resource offload disabled."
                    );
                    return {};
                }

                std::println(
                    "Static resource offload enabled (auto): {} ({} ms)",
                    selected,
                    latency
                );
                return std::string(selected);
            }).share();
    } else {
        if (g_offload_config.website == "jp") {
            offload_.resolved_website = MAIMAI_DX_OFFLOAD_WEBSITE_JP;
        } else if (g_offload_config.website == "eng") {
            offload_.resolved_website = MAIMAI_DX_OFFLOAD_WEBSITE_ENG;
        } else {
            offload_.resolved_website = g_offload_config.website;
        }
        offload_.resolved = true;
        std::println(
            "Static resource offload enabled: {}",
            offload_.resolved_website
        );
    }
}

std::string rewrite_api_resource_url(std::string url) {
    if (!g_offload_config.enabled
        || g_offload_config.api == OffloadConfig::APIMode::ORIGINAL) {
        return url;
    }
    if (!should_offload_url(url)) {
        return url;
    }

    auto website = get_offload_website();
    if (website.empty()) {
        return url;
    }

    auto relative = util::string::remove_prefix_r(url, url::ORIGIN);
    if (g_offload_config.api == OffloadConfig::APIMode::DIRECT) {
        return std::format("{}{}", website, relative);
    }
    if (g_offload_config.api == OffloadConfig::APIMode::PROXY) {
        return std::format(
            "{}{}{}",
            request_origin_,
            MAIMAI_DX_REVERSE_PROXY_PREFIX,
            relative
        );
    }
    return url;
}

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

    if (auto response = try_offload(method, session)) {
        return std::move(*response);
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
