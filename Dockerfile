FROM ubuntu:24.04 AS build
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake ninja-build bison pkg-config \
    libssl-dev libcurl4-openssl-dev libc-ares-dev ca-certificates \
    nodejs npm python3 python3-psycopg2 \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY . .
WORKDIR /app/source/upstream/neolith
ENV CMAKE_BUILD_PARALLEL_LEVEL=1
RUN cmake --preset linux -DNEOLITH_BUILD_TESTS=OFF \
 && cmake --build --preset pr-linux --target neolith --parallel 1
WORKDIR /app/server
RUN npm ci --omit=dev
WORKDIR /app
RUN python3 tools/build_player_codex.py || true
RUN mkdir -p source/upstream/mudlib/log/static source/upstream/mudlib/bin source/upstream/mudlib/data/board \
 && for d in login user mail; do for c in {a..z}; do mkdir -p "source/upstream/mudlib/data/$d/$c"; done; done \
 && chmod +x deploy/render/entrypoint.sh

ENV HOST=0.0.0.0
ENV PORT=10000
ENV MUD_HOST=127.0.0.1
ENV MUD_PORT=4001
ENV ZMUD_PORT=0
ENV TELNET_PORT=0
ENV DIRECT_HOST=127.0.0.1
EXPOSE 10000
CMD ["/app/deploy/render/entrypoint.sh"]
