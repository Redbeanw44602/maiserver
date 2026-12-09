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
    0x4511A10,
    int(int, char**)>
    main;

// xref string (intersection): "SetUin", "mars2 smc_manager is empty."
inline DefineFunction<
    WeChat,
    0x8E37E40,
    void(uint32_t)>
    set_uin;

/* find pattern:
   ```
   if ( (unsigned int)snprintf(
                       s,
                       maxlen: 0x100u,
                       format: "[sync] process msg count :%d,%d,%d",
                       -1227133513 * ((v8 - v7) >> 4),
                       a3,
                       a4) >= 0x100 )
       s[0] = 0;
   sub_450EBF0(a1: &v76, a2: s);
   *(_OWORD *)v63 = 0;
   v64 = 0;
   sub_62352D0(a1: v63, a2: 0x6DB6DB6DB6DB6DB7LL * ((a1[1] - *a1) >> 4));
   sub_6232750(a1: v63, a2: a1, a3: v58); <--- HERE
   ```
*/
inline DefineFunction<
    WeChat,
    0x6232750,
    void(const std::vector<MsgItem>&, void*, void*)>
    parse_newsync_messages;

// xref string: "host/libwmpf_host_export.so"
inline DefineFunction<
    WeChat,
    0x8543690,
    void*()>
    load_wmpf_host_export;

/* find pattern:
   ```
   sub_45A39A0(a1: v36, a2: "wmpf-yyb-plugin-path", a3: 20, a4: v15, a5: v18);
   sub_45A38C0(a1: v36, a2: "wmpf-yyb-plugin-version", a3: 23, a4: 0);
   v46 = 0;
   v47 = nullptr;
   v19 = (unsigned __int8 *)sub_738B050(); <--- HERE
   v20 = v19 + 1;
   v21 = *v19 >> 1;
   if ( (*v19 & 1) != 0 )
   {
       v20 = *((unsigned __int8 **)v19 + 2);
       v21 = *((_QWORD *)v19 + 1);
   }
   sub_47245E0(a1: v20, a2: v21, a3: &v46);
   v22 = (unsigned __int8)v46 >> 1;
   v23 = (char *)&v46 + 1;
   if ( (v46 & 1) != 0 )
   {
       v23 = (char *)v47;
       v22 = *((_QWORD *)&v46 + 1);
   }
   sub_45A39A0(a1: v36, a2: "device-id", a3: 9, a4: v23, a5: v22);
   ```
*/
inline DefineFunction<
    WeChat,
    0x738B050,
    LLVMStringNA*()>
    get_device_id;

/* 1. find pattern:
   ```
   .rodata:0000000000DFD1CA xmmword_DFD1CA  xmmword 284745504A2029676E702E2A28474E50h
   .rodata:0000000000DFD1CA                                         ; DATA XREF: sub_49ED0E0+458↓r <--- HERE
   .rodata:0000000000DFD1DA xmmword_DFD1DA  xmmword 4D4220296765706A2E2A2067706A2E2Ah
   .rodata:0000000000DFD1DA                                         ; DATA XREF: sub_49ED0E0+44D↓r
   .rodata:0000000000DFD1EA aPBmp           db 'P(*.bmp)',0
   .rodata:0000000000DFD1F3 aPagepath       db 'pagePath',0       
   ```
   2. find pattern (inside sub_49ED0E0):
   ```
   switch ( *((_DWORD *)a2 + 2) )
   {
   case 1:
       ...
       sub_772B480(a1: v36[0], a2: 1, a3: a1 + 792, a4: *a2, a5: a2 + 5); <--- HERE
       goto LABEL_26;
   case 2:
       ...
   case 4:
       ...
       strcpy((char *)v45, "PNG(*.png) JPEG(*.jpg *.jpeg) BMP(*.bmp)");
    ```
*/
inline DefineFunction<
    WeChat,
    0x772B480,
    void(void*, uint32_t, const LLVMStringNA&, uint32_t, const LLVMStringNA&)>
    send_biz_menu_event;

/* 1. xref string "MMInitCrashpadExport"
   2. xref again, find the function that contains "crashpad_handler"
   ```
   strcpy((char *)v35, " crashpad_handler");
   ```
   3. xref again, the target function is similar to:
   ```
   void sub_45CB7C0()
   {
   unsigned __int8 v0; // al
   int v1; // [rsp+4h] [rbp-44h] BYREF
   _DWORD v2[4]; // [rsp+8h] [rbp-40h] BYREF
   void *ptr; // [rsp+18h] [rbp-30h]
   _QWORD v4[4]; // [rsp+20h] [rbp-28h] BYREF

   memset(v4, 170, 24);
   ```
*/
inline DefineFunction<
    WeChat,
    0x45CB7C0,
    void()>
    init_crashpad;

/* 1. xref string "wxocr", there may be multiple results; look for a function similar to:
   ```
   void *__fastcall sub_81B5190(void *a1)
   {
     _QWORD v3[4]; // [rsp+0h] [rbp-48h] BYREF
     _BYTE v4[40]; // [rsp+20h] [rbp-28h] BYREF

     memset(v3, 170, 24);
     sub_4538510(a1: v3);
     sub_455F120(a1: 3, a2: v3);
     sub_4539450(a1: v4, a2: v3, a3: "wxocr", a4: 5);
     sub_4538700(a1: v3, a2: v4);
     func(a1: v4);
     if ( (v3[0] & 1) != 0 )
         sub_450D6A0(a1, a2: v3[2], a3: v3[1]);
     else
         qmemcpy(a1, v3, 24);
     func(a1: v3);
     return a1;
   }
   ```
   2. xref again, the target function contains many calls to `SetMMMojoEnvironmentCallbacks`
*/
inline DefineFunction<
    WeChat,
    0x81B33E0,
    uint32_t(void*)>
    init_wxocr;

// similar to init_wxocr, change "wxocr" to "wxplayer"
inline DefineFunction<
    WeChat,
    0x8190DF0,
    void(void*)>
    init_wxplayer;

// similar to init_wxocr, change "wxocr" to "wxplayer"
inline DefineFunction<
    WeChat,
    0x84E2BA0,
    void(void*)>
    init_wxplayer_2;

// similar to init_wxocr, change "wxocr" to "wxutility"
inline DefineFunction<
    WeChat,
    0x81A5E40,
    void(void*)>
    init_wxutility;

#define BrowserHost "libwmpf_host_export.so" // ----------------------------------

// xref string: "SendCloudProxyTransferRequest"
inline DefineFunction<
    BrowserHost,
    0x1EF5B0,
    void*(void*, uint32_t, const LLVMString&, void*)>
    send_cloud_proxy_transfer_request;

// xref string: "SendCloudProxyAuthRequest"
inline DefineFunction<
    BrowserHost,
    0x1EF130,
    void*(void*, uint32_t, const LLVMString&, void*)>
    send_cloud_proxy_auth_request;

// xref string: "RunCloudProxyCallback"
inline DefineFunction<
    BrowserHost,
    0x1EBCB0,
    void(void*, uint32_t, const LLVMString&)>
    run_cloud_proxy_callback;

// xref string: "InsertCloudProxyCallback"
inline DefineFunction<
    BrowserHost,
    0x1EF2F0,
    void*(void*, uint32_t, void*)>
    insert_cloud_proxy_callback;

/* 1. xref string: "InitCore"
   2. the target function is similar to:
   ```
   if ( (unsigned __int8)sub_1FC960(a1: 2) != 0 )
   {
       sub_1FC9D0(a1: &dest, a2: "../../flue/wmpf_host_interface/wmpf_runtime_proxy.cc", a3: 287, a4: 2);
       v4 = sub_125530(a1: &v59, a2: "InitCore", a3: 8);
       v5 = sub_125530(a1: v4, a2: ", runtime_path = ", a3: 17);
   ```
*/
inline DefineFunction<
    BrowserHost,
    0x26DF00,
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
    0x556F60,
    void*(void*, uint32_t)>
    wpkg_header_ctor;

inline DefineFunction<
    ILink2,
    0x556F90,
    void*(void*)>
    wpkg_header_dtor;

inline DefineFunction<
    ILink2,
    0x557000,
    void*(void*, uint32_t, uint64_t)>
    wpkg_header_set_u64;

inline DefineFunction<
    ILink2,
    0x557370,
    void*(void*, uint32_t, const LLVMStringNA&)>
    wpkg_header_set_string;

inline DefineFunction<
    ILink2,
    0x557450,
    int(const void*, uint32_t, uint64_t*)>
    wpkg_header_get_u64;

inline DefineFunction<
    ILink2,
    0x5574A0,
    int(const void*, uint32_t, LLVMStringNA*)>
    wpkg_header_get_string;

inline DefineFunction<
    ILink2,
    0x557CA0,
    uint64_t(void*, const char*, uint32_t)>
    wpkg_header_deserialize;

inline DefineFunction<
    ILink2,
    0x557C80,
    void*(const void*, char*, uint32_t*, uint32_t)>
    wpkg_header_serialize;

} // namespace mai::mem

// clang-format on
