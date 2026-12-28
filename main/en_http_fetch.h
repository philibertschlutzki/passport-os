#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

#ifdef ESP_PLATFORM
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#endif

namespace en_http {

using ChunkFn = bool (*)(const char *data, std::size_t len, void *ctx);
using CancelFn = bool (*)(void *ctx);

struct FetchOptions {
    int timeout_ms = 5000;
    int64_t deadline_us = 12000000;
    std::size_t max_bytes = 96 * 1024;
    const char *accept = "*/*";
    const char *user_agent = "PassportOS/0.2";
    CancelFn is_cancelled = nullptr;
    void *cancel_ctx = nullptr;
};

#ifdef ESP_PLATFORM
inline bool stream_get(const char *url, ChunkFn on_chunk, void *chunk_ctx,
                       const FetchOptions &opts = {}) {
    if (!url || !url[0] || !on_chunk) return false;
    if (opts.is_cancelled && opts.is_cancelled(opts.cancel_ctx)) return false;

    esp_http_client_config_t cfg{};
    cfg.url = url;
    cfg.timeout_ms = opts.timeout_ms;
    cfg.buffer_size = 1024;
    cfg.buffer_size_tx = 512;
    cfg.user_agent = opts.user_agent;
    cfg.keep_alive_enable = false;
    cfg.disable_auto_redirect = false;
    cfg.max_redirection_count = 3;
    if (std::strncmp(url, "https://", 8) == 0) {
        cfg.crt_bundle_attach = esp_crt_bundle_attach;
    }

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (!client) return false;
    esp_http_client_set_header(client, "Accept", opts.accept);
    esp_http_client_set_header(client, "Accept-Encoding", "identity");

    bool ok = false;
    std::size_t total = 0;
    if (esp_http_client_open(client, 0) == ESP_OK &&
        esp_http_client_fetch_headers(client) >= 0 &&
        esp_http_client_get_status_code(client) == 200) {
        const int64_t deadline = esp_timer_get_time() + opts.deadline_us;
        char chunk[512];
        while (total < opts.max_bytes && esp_timer_get_time() < deadline) {
            if (opts.is_cancelled && opts.is_cancelled(opts.cancel_ctx)) break;
            const int n = esp_http_client_read(client, chunk, sizeof(chunk));
            if (n < 0) break;
            if (n == 0) {
                ok = total > 0 && esp_http_client_is_complete_data_received(client);
                break;
            }
            if (!on_chunk(chunk, static_cast<std::size_t>(n), chunk_ctx)) {
                ok = true;  // Caller stopped early (e.g. reached item limit)
                break;
            }
            total += static_cast<std::size_t>(n);
        }
    }

    esp_http_client_close(client);
    esp_http_client_cleanup(client);
    return ok && !(opts.is_cancelled && opts.is_cancelled(opts.cancel_ctx));
}
#endif

// Streaming JSON object extractor: emits each balanced {...} object encountered
// inside a JSON array or wrapper without buffering the whole HTTP response.
template <std::size_t BufCap>
struct JsonObjectStream {
    char buf[BufCap] = {};
    std::size_t len = 0;
    int depth = 0;
    int target_depth = 1;  // 1 for top-level array [{...}], 2 for wrapper {"items":[{...}]}
    bool in_str = false;
    bool esc = false;
    bool overflow = false;

    template <typename EmitFn>
    void feed(const char *data, std::size_t n, EmitFn &&emit) {
        for (std::size_t i = 0; i < n; ++i) {
            const char c = data[i];
            if (depth == 0) {
                if (c == '{') {
                    depth = 1;
                    in_str = false;
                    esc = false;
                    overflow = false;
                    len = 0;
                    if (target_depth == 1 && len + 1 < BufCap) buf[len++] = c;
                }
                continue;
            }

            if (in_str) {
                if (len + 1 < BufCap) buf[len++] = c;
                else overflow = true;
                if (esc) {
                    esc = false;
                } else if (c == '\\') {
                    esc = true;
                } else if (c == '"') {
                    in_str = false;
                }
                continue;
            }

            if (c == '"') {
                in_str = true;
                if (depth >= target_depth) {
                    if (len + 1 < BufCap) buf[len++] = c;
                    else overflow = true;
                }
            } else if (c == '{') {
                ++depth;
                if (depth == target_depth) {
                    len = 0;
                    overflow = false;
                }
                if (depth >= target_depth) {
                    if (len + 1 < BufCap) buf[len++] = c;
                    else overflow = true;
                }
            } else if (c == '}') {
                if (depth >= target_depth) {
                    if (len + 1 < BufCap) buf[len++] = c;
                    else overflow = true;
                }
                if (depth == target_depth) {
                    if (!overflow && len > 0) {
                        buf[len] = '\0';
                        emit(buf);
                    }
                    len = 0;
                    overflow = false;
                }
                --depth;
            } else if (depth >= target_depth) {
                if (len + 1 < BufCap) buf[len++] = c;
                else overflow = true;
            }
        }
    }
};

// Streaming XML <item>...</item> extractor for podcast RSS feeds.
template <std::size_t BufCap>
struct XmlItemStream {
    static constexpr const char *kOpen = "<item";
    static constexpr const char *kClose = "</item>";
    char buf[BufCap] = {};
    std::size_t len = 0;
    std::size_t match = 0;
    bool in_item = false;
    bool overflow = false;

    template <typename EmitFn>
    void feed(const char *data, std::size_t n, EmitFn &&emit) {
        for (std::size_t i = 0; i < n; ++i) {
            const char c = data[i];
            if (!in_item) {
                if (c == kOpen[match]) {
                    ++match;
                    if (kOpen[match] == '\0') {
                        in_item = true;
                        match = 0;
                        len = 0;
                        overflow = false;
                        std::memcpy(buf, kOpen, 5);
                        len = 5;
                    }
                } else {
                    match = (c == kOpen[0]) ? 1 : 0;
                }
                continue;
            }
            if (len + 1 < BufCap) buf[len++] = c;
            else overflow = true;
            if (c == kClose[match]) {
                ++match;
                if (kClose[match] == '\0') {
                    if (!overflow) {
                        buf[len] = '\0';
                        emit(buf);
                    }
                    in_item = false;
                    match = 0;
                    len = 0;
                    overflow = false;
                }
            } else {
                match = (c == kClose[0]) ? 1 : 0;
            }
        }
    }
};

inline bool append_chunk_bounded(const char *data, std::size_t len, char *out,
                                 std::size_t cap, std::size_t &used) {
    if (!out || cap == 0 || used + 1 >= cap) return false;
    const std::size_t room = cap - 1 - used;
    const std::size_t take = len < room ? len : room;
    std::memcpy(out + used, data, take);
    used += take;
    out[used] = '\0';
    return take == len;
}

}  // namespace en_http
