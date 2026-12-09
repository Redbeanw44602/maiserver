# syntax=docker/dockerfile:1
FROM ubuntu:26.04

ARG TARGETARCH

ARG VERSION=dev-nightly
ARG BUILD_TYPE=release
ARG WECHAT_VERSION=4.1.13.29
ARG WECHAT_SHA256_x86_64=d5b21c6e21186a58b2c2fd41712a4ef90f9452735931a6b8500e85c5b0913b0b
ARG WECHAT_SHA256_arm64=b9ee12ba417ff68840d57020ef7014abb23c7b4f4c00ce807672b100c90bc853
ARG OS_NAME=ubuntu26

ENV DEBIAN_FRONTEND=noninteractive

RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt,sharing=locked \
    case "$TARGETARCH" in \
      amd64) ARCH=x86_64; WECHAT_SHA256=$WECHAT_SHA256_x86_64; ;; \
      arm64) ARCH=arm64; WECHAT_SHA256=$WECHAT_SHA256_arm64; ;; \
      *) echo "Unsupported architecture: $TARGETARCH" >&2; exit 1 ;; \
    esac \
 && apt-get update \
 && apt-get install -y --no-install-recommends \
        libglib2.0-0 libfontconfig1 libdbus-1-3 libnss3 libwayland-egl1 libegl1 libwayland-cursor0 libpulse0 \
        xvfb x11vnc novnc websockify \
        wget unzip \
 && wget -O wechat.deb https://github.com/Redbeanw44602/WeChatLinux/releases/download/${WECHAT_VERSION}/WeChatLinux_${ARCH}.deb \
 && wget -O maiserver.zip https://github.com/Redbeanw44602/maiserver/releases/download/${VERSION}/maiserver-${OS_NAME}-${ARCH}-${BUILD_TYPE}.zip \
 && echo "${WECHAT_SHA256} wechat.deb" | sha256sum -c - \
 && apt-get install -y ./wechat.deb \
 && unzip maiserver.zip \
 && mv maiserver-* maiserver \
 && apt-get purge -y --autoremove wget unzip \
 && rm -rf wechat.deb maiserver.zip \
 && rm -rf /var/lib/apt/lists/* \
 && rm -rf /opt/wechat/RadiumWMPF/runtime \
 && rm -rf /opt/wechat/wxutility \
 && rm -rf /opt/wechat/wxplayer \
 && rm -rf /opt/wechat/wxocr \
 && rm -rf /opt/wechat/libwxocr.so \
 && rm -rf /opt/wechat/wxutility

COPY --chmod=755 scripts/start_container.sh /start.sh

EXPOSE 8080 5900 6080
VOLUME ["/root"]
CMD ["/start.sh"]
