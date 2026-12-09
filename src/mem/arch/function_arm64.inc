// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#include <vector>

#include "mem/hook.h"
#include "mem/struct.h"

// clang-format off

namespace mai::mem {

#define WeChat "wechat" // ----------------------------------------------------

inline DefineFunction<
    WeChat,
    0x45565CC,
    int(int, char**)>
    main;

inline DefineFunction<
    WeChat,
    0x89B88B4,
    void(uint32_t)>
    set_uin;

inline DefineFunction<
    WeChat,
    0x60BD4DC,
    void(const std::vector<MsgItem>&, void*, void*)>
    parse_newsync_messages;

inline DefineFunction<
    WeChat,
    0x81A79B4,
    void*()>
    load_wmpf_host_export;

inline DefineFunction<
    WeChat,
    0x709F900,
    LLVMStringNA*()>
    get_device_id;

/* 1. xref string "PNG(*.png) JPEG(*.jpg *.jpeg) BMP(*.bmp)"
   2. find pattern
   ```
   switch ( v16 )
   {
       case 1:
       ...
       sub_740B658(a1: v68[0], a2: 1, a3: a1 + 792, a4: *a2, a5: a2 + 5); <--- HERE
   ```
*/
inline DefineFunction<
    WeChat,
    0x740B658,
    void(void*, uint32_t, const LLVMStringNA&, uint32_t, const LLVMStringNA&)>
    send_biz_menu_event;

/* 1. xref string "crashpad_handler"
   2. xref again, the target function is similar to:
   ```
   __int64 sub_45564CC()
   {
   unsigned __int8 v0; // w8
   _DWORD v2[4]; // [xsp+0h] [xbp-30h] BYREF
   void *ptr; // [xsp+10h] [xbp-20h]
   _QWORD v4[3]; // [xsp+18h] [xbp-18h] BYREF
   int v5; // [xsp+4Ch] [xbp+1Ch] BYREF

   memset(v4, 170, sizeof(v4));
   ```
*/
inline DefineFunction<
    WeChat,
    0x45564CC, 
    void()>
    init_crashpad;

inline DefineFunction<
    WeChat,
    0x7E598BC,
    uint32_t(void*)>
    init_wxocr;

inline DefineFunction<
    WeChat,
    0x7E37F78,
    void(void*)>
    init_wxplayer;

inline DefineFunction<
    WeChat,
    0x814DF6C,
    void(void*)>
    init_wxplayer_2;

inline DefineFunction<
    WeChat,
    0x7E4BF6C,
    void(void*)>
    init_wxutility;

#define BrowserHost "libwmpf_host_export.so" // ----------------------------------

inline DefineFunction<
    BrowserHost,
    0x201720,
    void*(void*, uint32_t, const LLVMString&, void*)>
    send_cloud_proxy_transfer_request;

inline DefineFunction<
    BrowserHost,
    0x201334,
    void*(void*, uint32_t, const LLVMString&, void*)>
    send_cloud_proxy_auth_request;

inline DefineFunction<
    BrowserHost,
    0x1FE35C,
    void(void*, uint32_t, const LLVMString&)>
    run_cloud_proxy_callback;

inline DefineFunction<
    BrowserHost,
    0x2014D0,
    void*(void*, uint32_t, void*)>
    insert_cloud_proxy_callback;

inline DefineFunction<
    BrowserHost,
    0x27A160,
    void(void*, void*)>
    init_browser;

inline ResolveFunction<
    BrowserHost,
    "GetBrowsingService",
    void*()>
    get_browsing_service;

#define ILink2 "libilink2.so" // -------------------------------------------------

inline DefineFunction<
    ILink2,
    0x582A78,
    void*(void*, uint32_t)>
    wpkg_header_ctor;

inline DefineFunction<
    ILink2,
    0x582AAC,
    void*(void*)>
    wpkg_header_dtor;

inline DefineFunction<
    ILink2,
    0x582B24,
    void*(void*, uint32_t, uint64_t)>
    wpkg_header_set_u64;

inline DefineFunction<
    ILink2,
    0x582F04,
    void*(void*, uint32_t, const LLVMStringNA&)>
    wpkg_header_set_string;

inline DefineFunction<
    ILink2,
    0x583010,
    int(const void*, uint32_t, uint64_t*)>
    wpkg_header_get_u64;

inline DefineFunction<
    ILink2,
    0x583064,
    int(const void*, uint32_t, LLVMStringNA*)>
    wpkg_header_get_string;

inline DefineFunction<
    ILink2,
    0x5837F4,
    uint64_t(void*, const char*, uint32_t)>
    wpkg_header_deserialize;

inline DefineFunction<
    ILink2,
    0x5837D4,
    void*(const void*, char*, uint32_t*, uint32_t)>
    wpkg_header_serialize;

} // namespace mai::mem

// clang-format on
