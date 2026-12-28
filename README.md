# Maiserver

This is a WeChat (for Linux) plugin that converts the functions of the `舞萌|中二` service account into an HTTP API, supports low-power devices.

> Compatible WeChat Version: **4.1.13.29 (x86_64, arm64)**

> [!TIP]
> Maiserver is still in the very early stages; it may crash or encounter other issues. Feel free to file an issue.

- [What problem does it solve?](#what-problem-does-it-solve)
- [Pros and Cons](#pros-and-cons)
- [Ecosystem](#ecosystem)
- [API Endpoints](#api-endpoints)
  - [Basic](#basic)
  - [Basic (ReverseProxy)](#basic-reverseproxy)
  - [Basic (HTMLparser)](#basic-htmlparser)
  - [Streaming](#streaming)
- [Static Resource Offloading](#static-resource-offloading)
- [Installation](#installation)
- [Installation (manually)](#installation-manually)
  - [Compile Guidelines](#compile-guidelines)
  - [About the Cloud Proxy Device ID](#about-the-cloud-proxy-device-id)
  - [About Slim Mode](#about-slim-mode)
  - [Bwrap](#bwrap)
- [Available Environment Variables](#available-environment-variables)
- [License](#license)

## What problem does it solve?

If you think offering game features on a WeChat service account isn't a problem, then you've come to the wrong place.

- WeChat is actually very difficult to use, but I have no choice but to use it.
- The Wahlap server is sometimes unstable, but WeChat hasn't handled this very well.
- NET has been embedded in the WeChat browser, resulting in a combination of two clunky entities.
- If you need to quickly extract `MAID` or `AIMETOKEN`, this plugin can help you (no need to capture packets).

## Pros and Cons

- Supports unattended operation and provides RESTful + Streaming APIs.
- It does not rely on WMPF[^1], which will save a significant amount of memory.
- The Linux version of WeChat has difficulty detecting injections, so your account is *relatively* secure.
- Access the WeChat GUI via [noVNC](https://novnc.com) (Integrated inside the Docker image).

But,
- It cannot bypass WeChat's restriction that allows only one PC login at a time.
- Its goal is to inject into WeChat, not to reverse-engineer the protocol, so it still requires running the WeChat application.

> [!WARNING]
> I will not be held responsible for any consequences, including permanent account suspension. Please use at your own risk.

## Ecosystem

 - [MaiPush](https://github.com/Redbeanw44602/maipush) - Push your MaimaiDX gameplay records to the Telegram Channel
 - 🤖 [Wahlap-Has-Moved-To-Telegram](https://github.com/Redbeanw44602/wahlap-has-moved-to-telegram) - Attempting to replicate the features of a WeChat Service Account

*Projects marked with 🤖 are primarily completed by AI.*  
*Feel free to add your project here!*  

## API Endpoints

### Basic

The basic APIs are RESTful, and all API calls are blocking.

- `/api/v1/auth/qrcode` - Generate a Player QR Code

After calling this API, it will wait for 15 seconds. If a response is received from the WeChat server before the timeout, that response will be returned; otherwise, a timeout will be returned. If this API is called multiple times within 15 seconds, all requests will be merged, and the same result will ultimately be returned.

This API shares a timeout timer with the corresponding Streaming API, which means the actual wait time may be less than 15 seconds.

> [!NOTE]
> **Why is the timeout 15 seconds?**  
> According to the [WeChat Service Account development documentation](https://developers.weixin.qq.com/doc/service/guide/product/message/Passive_user_reply_message.html) *"If the WeChat server does not receive a response within 5 seconds, it will disconnect and resend the request, retrying a total of 3 times."*

> [!WARNING]
> This API cannot guarantee that the received QR code remains usable; we recommend using the Streaming API.

```json
{
    "code": 0,
    "message": "Success.",
    "data": {
        "url": "https://wq.wahlap.net/qrcode/req/MAID...",
        "description": "把下方二维码对准机台扫描处，可用机台有【舞萌DX】和【中二节奏】\n有效期限 : 9/11 16:17",
        "maid": "...",
        "expires_in": 1789114620
    }
}
```

- `/api/v1/auth/aimetoken/maimai-dx` - Get the authorized URL used to log in to the maimai DX NET.
```json
{
    "code": 0,
    "message": "Success.",
    "data": {
        "url": "https://maimai.wahlap.com/maimai-mobile/?t=..."
    }
}
```

- `/api/v1/auth/aimetoken/chunithm` - Get the authorized URL used to log in to the CHUNITHM NET.
```json
{
    "code": 0,
    "message": "Success.",
    "data": {
        "url": "https://chunithm.wahlap.com/mobile/?t=..."
    }
}
```

> [!NOTE]
> [Partial WAF Rules for maimai DX NET (CN)](https://github.com/Redbeanw44602/maiserver/blob/fd7a57d346da5469e9de1e2cdf566c06c3c59b13/src/service/maimai-dx/rate_limiter.h#L15)

### Basic (ReverseProxy)

This API endpoint is equivalent to https://maimai.wahlap.com. If you want to access the home page, you can go to `/api/v1/maimai-dx/reverse-proxy/maimai-mobile/home/`. The reverse proxy server acting as an intermediary to automatically set the appropriate user agent, complete WeChat OAuth authentication, remove copy restrictions from the page, and schedule requests based on quotas (in progress).

 - `/api/v1/maimai-dx/reverse-proxy`

<img width="777" height="456" alt="image" src="https://github.com/user-attachments/assets/35c5675f-9941-4db9-92a9-5213757e62d5" />

### Basic (HTMLparser)

These APIs are implemented by parsing HTML. 

 - `/api/v1/maimai-dx/player/info` - Get the player's basic information.
```json
{
    "code": 0,
    "message": "Success.",
    "data": {
        "avatar_url": "https://maimai.wahlap.com/maimai-mobile/img/Icon/6f1133b39d57b8f7.png",
        "name": "ＦＵＬＬＷＩＤＴＨ",
        "trophy": "わんちゃん",
        "dx_rating": 12345,
        "star_count": 145,
        "course_rank": "初段",
        "class_rank": "B5"
    }
}
```

 - `/api/v1/maimai-dx/player/rating` - Get the player's detailed DX rating data.
```json
{
    "code": 0,
    "message": "Success.",
    "data": {
        "best_15": [
            {
                "id": "b951bae8a5c08b...",
                "name": "Synthesis.",
                "kind": "DX",
                "difficulty": "EXPERT",
                "level": "12+",
                "score": 100.1459,
                "score_rank": "SSS"
            },
            ...
        ],
        "best_35": [ ... ],
        "candidate_best_15": [ ... ],
        "candidate_best_35": [ ... ]
    }
}
```

 - `/api/v1/maimai-dx/player/record/music?id={encodeURIComponent(ID)}` - Get the player's record about a specific song.
```json
{
    "code": 0,
    "message": "Success.",
    "data": {
        "name": "Synthesis.",
        "description": "tn-shi",
        "cover_url": "https://maimai.wahlap.com/maimai-mobile/img/Music/27619d6525a81f92.png",
        "kind": "DX",
        "category": "其他游戏",
        "levels": [
            {
                "level": "12+",
                "score": 100.1459,
                "score_rank": "SSS",
                "dx_score": 1791,
                "dx_score_full": 1935,
                "dx_star": 1,
                "singleplayer_bonus": "FULL_COMBO",
                "multiplayer_bonus": "SYNC_PLAY",
                "last_play_time": "2026/10/01 15:28",
                "play_count": 10
            },
            ...
        ]
    }
}
```

- `/api/v1/maimai-dx/player/recent` - Get the player's recent play records.
```
{
    "code": 0,
    "message": "Success.",
    "data": {
        "records": [
            {
                "name": "ザムザ",
                "cover_url": "https://maimai.wahlap.com/maimai-mobile/img/Music/8032e0a4e5be70bf.png",
                "kind": "DX",
                "difficulty": "MASTER",
                "level": "12+",
                "score": 99.9252,
                "score_rank": "SS_PLUS",
                "dx_score": 1630,
                "dx_score_full": 1902,
                "dx_star": 1,
                "new_record": {
                    "score": false,
                    "dx_score": false
                },
                "singleplayer_bonus": "NONE",
                "multiplayer_bonus": "SYNC_PLAY",
                "no": 2,
                "rank": 1,
                "play_time": "2026/12/20 18:18",
                "id": "32,1797761890"
            },
            ...
        ]
    }
}
```

- `/api/v1/maimai-dx/player/recent/detail?id={encodeURIComponent(ID)}` - Get details on the players' recent play record.
```
{
    "code": 0,
    "message": "Success.",
    "data": {
        "fast": 16,
        "late": 13,
        "dx_rating": 13542,
        "dx_rating_growth_value": 0,
        "max_combo": 390,
        "max_combo_full": 634,
        "max_sync": 259,
        "max_sync_full": 1268,
        "judgements": {
            "tap": {
                "critical_perfect": null,
                "perfect": 415,
                "great": 23,
                "good": 2,
                "miss": 2
            },
            "hold": {
                "critical_perfect": null,
                "perfect": 64,
                "great": 4,
                "good": 0,
                "miss": 0
            },
            "slide": {
                "critical_perfect": null,
                "perfect": 53,
                "great": 0,
                "good": 0,
                "miss": 0
            },
            "touch": null,
            "break": {
                "critical_perfect": 21,
                "perfect": 9,
                "great": 0,
                "good": 0,
                "miss": 0
            }
        }
    }
}
```

### Streaming

 - `/api/v1/stream`

The Streaming API complements the Basic API. It has three basic message types. `S` stands for Server, and `C` stands for Client.

 1. Command Message (C->S) 

To request the server to perform certain operations.

```json
{
    "path": "/auth/...",
    "echo": 1919810 # non-zero, optional
}
```

Currently Existing Commands

 - `/auth/qrcode`

 2. Reply Message (S->C)

The server responds to specific client messages; if the client message contains an "echo," it will be included in the response. Please note that there is no guarantee that all client messages will receive a reply.

```json
{
    "type": "reply",
    "echo": 1919810, # optional
    "code": 0,
    "message": "...",
    "data": { ... }  # optional if code != 0
}
```

 3. Broadcast Message (S->C)

The server broadcasts messages to all connected clients.

```json
{
    "type": "broadcast",
    "sub_type": "...",
    "data": { ... }
}
```

Currently Existing Subtypes

 - `qrcode-received` The WeChat server has pushed a new player QR code.

#### Examples

```
connected to ws://127.0.0.1:8080/api/v1/stream
C->S| hello
S->C| { "type": "reply", "code": 3, "message": "Illegal request." }
C->S| { "path": "/auth/qrcode" }
S->C| { "type": "broadcast", "sub_type": "qrcode_received", "data": { "url": "https://wq.wahlap.net/qrcode/req/MAID...", "description": "把下方二维码对准机台扫描处，可用机台有【舞萌DX】和【中二节奏】\n有效期限 : 10/31 02:35", "maid": "...", "expires_in": 1793385300 } }
>>> user tapped 'Player QR Code' twice in WeChat on their phone <<<
S->C| { "type": "broadcast", "sub_type": "qrcode_received", "data": { "url": "https://wq.wahlap.net/qrcode/req/MAID...", "description": "把下方二维码对准机台扫描处，可用机台有【舞萌DX】和【中二节奏】\n有效期限 : 11/31 03:35", "maid": "...", "expires_in": 1796067300 } }
S->C| { "type": "broadcast", "sub_type": "qrcode_received", "data": { "url": "https://wq.wahlap.net/qrcode/req/MAID...", "description": "把下方二维码对准机台扫描处，可用机台有【舞萌DX】和【中二节奏】\n有效期限 : 12/31 04:35", "maid": "...", "expires_in": 1798662900 } }
```

## Static Resource Offloading

<img width="490" height="138" alt="image" src="https://github.com/user-attachments/assets/cd9bda02-c741-44df-b173-a14913c0d2b7" />

<sub>If you use maimai DX NET provided by Wahlap, this page will surely look familiar to you.</sub>

This is caused by requests being blocked by Tencent Cloud EdgeOne, with the most common trigger being excessively fast request rates. However, due to improper policies, requests sent by the website itself often trigger these blocks as well.

Maiserver offers a solution that can largely avoid this issue: Since a large number of requests typically come from static resources (such as song cover images), and the international and Japanese versions of NET use the same software, their static resource links are interchangeable. Maiserver can automatically route static resource requests to alternative addresses.

Since this feature is somewhat of a hack, so it is **disabled by default**. To enable it, simply set the `MAISERVER_OFFLOAD=1` environment variable. The default settings should work for most situations, but you can fine-tune them. For details, see the *Available Environment Variables* section.

### Behavior of Resource URLs in the API

By default, the resource URLs returned by the API remain unchanged. You can change this behavior using `MAISERVER_OFFLOAD_API` environment variable:

Value | Resource URL | Description
-|-|-
`original` (default) | `https://maimai.wahlap.com/maimai-mobile/img/Icon/6f1133b39d57b8f7.png` | -
`direct` | `https://maimaidx-eng.com/maimai-mobile/img/Icon/6f1133b39d57b8f7.png` | Replace the resource URL directly with the alternate URL.
`proxy` | `https://yourserver.example.com/api/v1/maimai-dx/reverse-proxy/maimai-mobile/img/Icon/6f1133b39d57b8f7.png` |  Replace the resource URL with the URL after it has been reverse-proxied.

### Images with localized text

Some images may contain localized text, and routing all of them could result in noticeable inconsistencies in the website's interface style. By default, only images that do not contain localized text are forwarded. You can modify this behavior using the `MAISERVER_OFFLOAD_RESOURCES` environment variable.

Resource | Description
-|-
`img` | Image files
`nimg` | Image files without localized text
`css` | CSS files
`js` | JS files

## Installation

The simplest and most recommended installation method is to use Docker Compose, which will automatically set up the environment for you and handle the details.

> Please follow the guidelines for your distribution to set up docker-compose.

Clone this repository:
```bash
git clone https://github.com/Redbeanw44602/maiserver.git && cd maiserver
```

Copy the `.env` file:
```bash
cp .env.example .env
```

By default, Maiserver listens on port `8080`, while noVNC (WeChat GUI) listens on port `6080`. You can change these settings as needed:

```
MAISERVER_PORT=8080
NOVNC_PORT=6080
```

> [!WARNING]
> Maiserver and noVNC listen on `127.0.0.1` by default because they are configured or designed not to support authentication. If you want to make these services available on the public internet, please use Nginx as a reverse proxy and configure authentication measures appropriately.

> [!CAUTION]
> Please do **NOT** attempt to expose ports 6080 or 8080 DIRECTLY to the public internet, as this will result in your account credentials being stolen!

<details>
<summary>Sample: Using Nginx as a reverse proxy and exposing the service to the public internet via Cloudflared</summary>

### Nginx

> Please follow the guidelines for your distribution to set up nginx.

The following example sets up a reverse proxy for Maiserver and noVNC on port `8081`. For Maiserver (`/`), it will verify whether the requester has the expected `X-Auth-Token` header, while for noVNC (`/novnc`), it will display a pop-up window prompting the user to enter a username and password.  

First, set the username and password for logging into noVNC:
```bash
# Please replace <USERNAME> and <PASSWORD>!
echo "<USERNAME>:$(openssl passwd -apr1 <PASSWORD>)" > /etc/nginx/.htpasswd
```

The following example does not have HTTPS configured and listens on `127.0.0.1`, as it will be used by Cloudflared next.
```nginx
# Please replace <TOKEN>!
# If you have modified the port mapping, please update it accordingly.
map $http_upgrade $connection_upgrade {
    default upgrade;
    ''      close;
}

map $http_x_forwarded_proto $proxy_x_forwarded_proto {
    default $http_x_forwarded_proto;
    ''      $scheme;
}

server {
    listen 127.0.0.1:8081;

    absolute_redirect off;

    proxy_http_version 1.1;
    proxy_set_header Upgrade $http_upgrade;
    proxy_set_header Connection $connection_upgrade;
    proxy_set_header Host $http_host;
    proxy_set_header X-Real-IP $remote_addr;
    proxy_set_header X-Forwarded-For $proxy_add_x_forwarded_for;
    proxy_set_header X-Forwarded-Proto $proxy_x_forwarded_proto;

    rewrite ^/novnc/?$ /novnc/vnc.html permanent;

    location / {
        if ($http_x_auth_token != "<TOKEN>") {
            return 401;
        }
        proxy_pass http://127.0.0.1:8080;
    }

    location /novnc/ {
        auth_basic "noVNC";
        auth_basic_user_file /etc/nginx/.htpasswd; 
        proxy_pass http://127.0.0.1:6080/;
    }
}
```

Save the configuration to `/etc/nginx/conf.d/maiserver.conf`, then restart the nginx service.

### Cloudflared

> Please follow the guidelines for your distribution and [cloudflare docs](https://developers.cloudflare.com/tunnel/get-started/) to set up cloudflared.

Navigate to <ins>Protect & Connect</ins> > <ins>Networking</ins> > <ins>Tunnels</ins>, then <ins>Create Tunnel</ins>

<img width="1905" height="212" alt="image" src="https://github.com/user-attachments/assets/3eeb7b76-1913-4fe7-a55f-5a6c75e06a6b" />

Once the tunnel has been created + connected, navigate to <ins>Routes</ins> and then click <ins>Add route</ins>, select <ins>Published application</ins>

<img width="1316" height="887" alt="image" src="https://github.com/user-attachments/assets/d9dc6680-1ca4-4ddf-91c4-ed913cac22dc" />

Select a <ins>Domain</ins>, then enter a <ins>Subdomain</ins>, set `http://127.0.0.1:8081` as the <ins>Service URL</ins>.

<img width="1316" height="1196" alt="image" src="https://github.com/user-attachments/assets/f740c845-963b-435a-bdbb-89bf6765872c" />

Click <ins>Add route</ins>, and your service is now deployed to the public internet!

---

</details>

Start the container and automatically update it on every startup:
```bash
docker compose up --pull always
```

If you do not want automatic updates:
```bash
docker compose up
```

If everything is working properly, you should now be able to access the WeChat at: http://127.0.0.1:6080/vnc.html

Please log in to WeChat so you can use the API.

Stop the container:

> [!NOTE]
> WeChat data is persistently stored in the `maiserver_data` Docker volume.

```bash
docker compose down
```

## Installation (manually)

Please compile it yourself, or download [precompiled binaries](https://github.com/Redbeanw44602/maiserver/releases).

Simply set the `MAISERVER_CLOUD_PROXY_DEVICE_ID` environment variable and find a way to inject `libmaiserver.so` into `wechat`; `LD_PRELOAD` is supported.

The simplest startup command might look like this: please do not copy it directly! Refer to the text below to obtain the device ID.
```bash
export MAISERVER_CLOUD_PROXY_DEVICE_ID='E2NnKfY4zFAGg3gYpqcIPdFzlMigHitX8MIyXuyVXBI='
export LD_PRELOAD='/path/to/libmaiserver.so'
wechat
```

If Maiserver runs successfully, it will print something like the following to stdout:

```
Hello maiserver!
The device ID is set to: 13636729f638cc5006837818a6a7083dd17394c8a01e2b57f0c2325eec955c12
Starting to listen on 0.0.0.0:8080 ...
```

### Compile Guidelines

Maiserver uses the Meson build system and Conan to manage dependencies. To compile it yourself, you will need:
 - Conan 2
 - Compilers that support C++23 (`clang` is recommended)
 - Standard library that supports C++23 (`libstdc++` is recommended)

> **Technical Details**  
> WeChat uses at least two different configurations of the `libc++`, but Maiserver *should* handle this well. Therefore, the build of Maiserver is not affected by the standard library used by WeChat (See [mem/std_string.h](src/mem/std_string.h)).

First, select a [compilation profile](.conan2/profiles); for cross-compilation, you’ll need to select two.

Install Dependencies:
```bash
# conan install . -pr:a build-clang-libstdc++-debug -b missing -of=build/conan # native compiling
# conan install . -pr:b build-gcc-debug -pr:h host-gcc-debug-aarch64 -b missing -of=build/conan # cross compiling to aarch64
source build/conan/conanbuild.sh
```

Configure the project:
```bash
# meson setup build --native-file build/conan/conan_meson_native.ini # native compiling
# meson setup build --cross-file build/conan/conan_meson_cross.ini # cross compiling to aarch64
```

Compile the project:
```bash
meson compile -C build
```

### About the Cloud Proxy Device ID

This is a 32-byte ID **randomly generated** by WMPF to retrieve session information from WeChat server. If you still need to use WeChat, I don’t recommend generating one yourself; you can simply use the same ID as WMPF:

> [!TIP]
> Depending on the distribution and/or whether you are using bwrap, the data directory may vary; please refer to the notes below.

```bash
$ grep -r 'kTdiKeyDeviceId' ~/.xwechat
/home/neko/.xwechat/radium/ilink/xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx/wechat/cloud_account.txt:kTdiKeyDeviceId=E2NnKfY4zFAGg3gYpqcIPdFzlMigHitX8MIyXuyVXBI=
```

The content following `kTdiKeyDeviceId=` is what you need; please refer to the instructions above for setting the environment variable.

The device ID is generated once when you log in to WMPF. If you have disabled WMPF, you can generate it yourself:

```bash
$ openssl rand 32 | base64 -w 0
E2NnKfY4zFAGg3gYpqcIPdFzlMigHitX8MIyXuyVXBI=
```

### About Slim Mode

When slim mode is enabled, Maiserver will save as much memory as possible at the expense of WeChat functionality, making it suitable for running on low-power devices.

Maiserver has fully reverse-engineered the OAuth request process, so it can run by relying solely on the WeChat main process. Currently, slim mode blocks some child processes:

- WeChatAppEx (WMPF)
- wxocr
- wxutility
- wxplayer
- crashpad

```bash
export MAISERVER_SLIM=1
```

Memory usage for reference:

<img width="1716" height="814" alt="image" src="https://github.com/user-attachments/assets/ebf55971-0404-4cb6-8640-ce098b899942" />

### Bwrap

If you're running WeChat in bwrap. For example, I'm using [aur/wechat-universal-bwrap](https://aur.archlinux.org/packages/wechat-universal-bwrap), some things might be different:

- The data path depends on the mount point. Please check your startup script:
```bash
--bind "${WECHAT_HOME_DIR}" "${HOME}"
```
- Pass the environment variables to bwrap:
```bash
--ro-bind "/path/to/maiserver/" "/tmp/maiserver"
--setenv MAISERVER_CLOUD_PROXY_DEVICE_ID "E2NnKfY4zFAGg3gYpqcIPdFzlMigHitX8MIyXuyVXBI="
--setenv MAISERVER_SLIM "1"
--setenv LD_PRELOAD "/tmp/maiserver/libmaiserver.so"
```
- Maiserver requires HTTPS (cURL)
```bash
--ro-bind /etc/ssl/certs/ca-certificates.crt{,}
```

## Available Environment Variables

Environment Variable | Default Value | Description
-|-|-
`MAISERVER_LISTEN_ADDRESS` | `0.0.0.0` | The address that the web server listen on.
`MAISERVER_LISTEN_PORT` | `8080` | The port that the web server listen on.
`MAISERVER_CLOUD_PROXY_DEVICE_ID` | - | This variable must be set manually; see above for details.
`MAISERVER_SLIM` | `0` | Options for running with low memory; see above for details.
`MAISERVER_RETRY_ONCE_MORE` | `1` | Retry idempotent requests once on invalid session.
`MAISERVER_OFFLOAD` | `0` | Master switch for static resource offloading; see above for details.
`MAISERVER_OFFLOAD_WEBSITE` | `auto` | Target website for offloading (`auto`, `jp`, `eng`, or custom URL).
`MAISERVER_OFFLOAD_API` | `original` | API static resource URL rewrite mode (`original`, `direct`, `proxy`).
`MAISERVER_OFFLOAD_FALLBACK` | `1` | Fall back to the origin URL when an offloaded request fails.
`MAISERVER_OFFLOAD_RESOURCES` | `nimg,css,js` | Comma-separated resource types to offload (`css`, `js`, `img`, `nimg`).

## License

GPLv3

[^1]: WMPF (WeChat Mini Program Framework) is a Chromium-based standalone process that is launched by WeChat.
