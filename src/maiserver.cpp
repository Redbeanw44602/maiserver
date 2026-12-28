// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#include <asio/ip/address.hpp>

#include "api/basic.h"
#include "api/streaming.h"
#include "config.h"
#include "error.h"
#include "mem/function.h"
#include "mem/signal.h"
#include "util/base64.h"
#include "util/env.h"
#include "util/string.h"

using namespace mai;
using namespace mai::util;
using namespace mai::mem;
using namespace mai::api;

template <typename T>
auto environment(string::Literal name) {
    auto result = env::get<T>(name);
    if (!result && result.error() != MaiError::ENVIRONMENT_VARIABLE_NOT_FOUND) {
        std::println(
            "Invalid {} [error: \"{}\"]; use the default value.",
            static_cast<std::string_view>(name),
            to_string(result.error())
        );
    }
    return result;
}

auto config_from_environment() {
    // clang-format off
    struct {
        std::string   address         = "0.0.0.0";
        uint16_t      port            = 8080;
        std::string   device_id;
        bool          slim            = false;
        bool          retry_once_more = true;
        OffloadConfig offload         = {
            .enabled   = false,
            .website   = "auto",
            .api       = OffloadConfig::APIMode::ORIGINAL,
            .fallback  = true,
            .resources = {
                .css  = true,
                .js   = true,
                .img  = false,
                .nimg = true,
            },
        };
    } config;

    auto address           = environment <std::string> ("MAISERVER_LISTEN_ADDRESS");
    auto port              = environment <uint16_t>    ("MAISERVER_LISTEN_PORT");
    auto device_id         = environment <std::string> ("MAISERVER_CLOUD_PROXY_DEVICE_ID");
    auto slim              = environment <bool>        ("MAISERVER_SLIM");
    auto retry_once_more   = environment <bool>        ("MAISERVER_RETRY_ONCE_MORE");
    auto offload           = environment <bool>        ("MAISERVER_OFFLOAD");
    auto offload_website   = environment <std::string> ("MAISERVER_OFFLOAD_WEBSITE");
    auto offload_api       = environment <std::string> ("MAISERVER_OFFLOAD_API");
    auto offload_fallback  = environment <bool>        ("MAISERVER_OFFLOAD_FALLBACK");
    auto offload_resources = environment <std::string> ("MAISERVER_OFFLOAD_RESOURCES");
    // clang-format on

    if (address) {
        asio::error_code ec;
        asio::ip::make_address(*address, ec);
        if (!ec) {
            std::println(
                "Invalid address '{}'; use the default value '{}'.",
                *address,
                config.address
            );
        } else {
            config.address = *address;
        }
    }

    if (port) {
        config.port = *port;
    }

    if (device_id) {
        device_id = base64::decode(*device_id);
        if (!device_id || device_id->size() != 32) {
            std::println(
                "Invalid device ID; it must be 32 bytes long and "
                "base64-encoded."
            );
        } else {
            config.device_id = *device_id;
        }
    }

    if (slim) {
        config.slim = *slim;
    }

    if (retry_once_more) {
        config.retry_once_more = *retry_once_more;
    }

    if (offload) {
        config.offload.enabled = *offload;
    }

    if (offload_website) {
        auto value = string::strip(*offload_website);
        while (value.ends_with('/')) {
            value.remove_suffix(1);
        }
        auto lower_val = string::lower(std::string(value));
        if (lower_val == "auto" || lower_val == "jp" || lower_val == "eng") {
            config.offload.website = lower_val;
        } else if (string::is_url(value)) {
            config.offload.website = std::string(value);
        } else {
            std::println(
                "Invalid offload website '{}'; use the default value 'auto'.",
                *offload_website
            );
        }
    }

    if (offload_api) {
        auto lower_val =
            string::lower(std::string(string::strip(*offload_api)));
        if (lower_val == "original") {
            config.offload.api = OffloadConfig::APIMode::ORIGINAL;
        } else if (lower_val == "direct") {
            config.offload.api = OffloadConfig::APIMode::DIRECT;
        } else if (lower_val == "proxy") {
            config.offload.api = OffloadConfig::APIMode::PROXY;
        } else {
            std::println(
                "Invalid MAISERVER_OFFLOAD_API '{}'; use the default value "
                "'original'.",
                *offload_api
            );
        }
    }

    if (offload_fallback) {
        config.offload.fallback = *offload_fallback;
    }

    if (offload_resources) {
        auto parsed = OffloadConfig::Resources{false, false, false, false};
        auto valid  = true;
        auto raw    = string::strip(*offload_resources);
        if (!raw.empty()) {
            for (auto token : string::split_view(raw, ",")) {
                auto item = string::lower(std::string(string::strip(token)));
                if (item.empty()) continue;
                if (item == "css") {
                    parsed.css = true;
                } else if (item == "js") {
                    parsed.js = true;
                } else if (item == "img") {
                    parsed.img = true;
                } else if (item == "nimg") {
                    parsed.nimg = true;
                } else {
                    valid = false;
                    break;
                }
            }
        }
        if (valid) {
            config.offload.resources = parsed;
        } else {
            std::println(
                "Invalid offload resources '{}'; use the default value "
                "'nimg,css,js'.",
                *offload_resources
            );
        }
    }

    return config;
}

HOOK(main, int argc, char** argv) {
    std::println("Hello maiserver!");

    auto config = config_from_environment();

    if (config.device_id.empty()) {
        std::println("The device ID environment variable must be set.");
        return origin(argc, argv);
    }

    g_cloud_proxy_device_id = config.device_id;
    g_slim                  = config.slim;
    g_retry_once_more       = config.retry_once_more;
    g_offload_config        = config.offload;

    std::println("The device ID is set to: {}", string::hex(config.device_id));

    BasicAPI     basic_api(config.address, config.port);
    StreamingAPI streaming_api;
    basic_api.start_server();
    basic_api.upgradable(streaming_api.get_server());

    return origin(argc, argv);
};

HOOK(set_uin, uint32_t uin) {
    g_uin = uin;
    return origin(uin);
}

HOOK(load_wmpf_host_export) {
    auto ret = origin();
    on_lib_wmpf_host_export_ready();
    return ret;
}

static CTOR_PRIORITY_MIDDLE void init() {
    // Prevent LD_PRELOAD Injection into Child Processes.
    unsetenv("LD_PRELOAD");
}
