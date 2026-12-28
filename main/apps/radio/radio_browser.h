#pragma once

#include <cctype>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "en_http_fetch.h"

namespace radio_browser {

// Round-robin HTTP endpoint avoids TLS RAM overhead alongside MP3/AAC playback on ESP32-C3.
inline constexpr const char *kDefaultBaseUrl = "http://de1.api.radio-browser.info/json";

struct Station {
    char name[96] = {};
    char url[256] = {};
    char country[48] = {};
    char state[48] = {};
    char tags[64] = {};
};

inline bool url_encode(const char *src, char *dst, std::size_t cap) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    if (!src || !dst || cap == 0) return false;
    std::size_t out = 0;
    for (const auto *p = reinterpret_cast<const unsigned char *>(src); *p; ++p) {
        if (std::isalnum(*p) || *p == '-' || *p == '_' || *p == '.' || *p == '~') {
            if (out + 2 > cap) return false;
            dst[out++] = static_cast<char>(*p);
        } else {
            if (out + 4 > cap) return false;
            dst[out++] = '%';
            dst[out++] = kHex[*p >> 4];
            dst[out++] = kHex[*p & 0x0F];
        }
    }
    dst[out] = '\0';
    return true;
}

inline bool build_top_url(char *out, std::size_t cap, unsigned limit = 16, unsigned offset = 0,
                          const char *base_url = kDefaultBaseUrl) {
    const int n = std::snprintf(
        out, cap, "%s/stations/search?order=clickcount&reverse=true&hidebroken=true&limit=%u&offset=%u",
        base_url, limit, offset);
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool build_country_url(char *out, std::size_t cap, const char *country_code,
                              unsigned limit = 16, unsigned offset = 0,
                              const char *base_url = kDefaultBaseUrl) {
    if (!country_code || !country_code[0]) return false;
    char enc[32] = {};
    if (!url_encode(country_code, enc, sizeof(enc))) return false;
    const int n = std::snprintf(
        out, cap,
        "%s/stations/bycountrycodeexact/%s?order=clickcount&reverse=true&hidebroken=true&limit=%u&offset=%u",
        base_url, enc, limit, offset);
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool build_tag_url(char *out, std::size_t cap, const char *tag,
                          unsigned limit = 16, unsigned offset = 0,
                          const char *base_url = kDefaultBaseUrl) {
    if (!tag || !tag[0]) return false;
    char enc[96] = {};
    if (!url_encode(tag, enc, sizeof(enc))) return false;
    const int n = std::snprintf(
        out, cap,
        "%s/stations/bytag/%s?order=clickcount&reverse=true&hidebroken=true&limit=%u&offset=%u",
        base_url, enc, limit, offset);
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool build_name_url(char *out, std::size_t cap, const char *query,
                           unsigned limit = 16, unsigned offset = 0,
                           const char *base_url = kDefaultBaseUrl) {
    if (!query || !query[0]) return false;
    char enc[128] = {};
    if (!url_encode(query, enc, sizeof(enc))) return false;
    const int n = std::snprintf(
        out, cap,
        "%s/stations/byname/%s?order=clickcount&reverse=true&hidebroken=true&limit=%u&offset=%u",
        base_url, enc, limit, offset);
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

// Extracts a JSON string value for `key` from a single station object without heap allocation.
inline bool extract_json_string(const char *obj, const char *key, char *out, std::size_t cap) {
    if (!obj || !key || !out || cap == 0) return false;
    out[0] = '\0';
    char pat[48] = {};
    const int pn = std::snprintf(pat, sizeof(pat), "\"%s\"", key);
    if (pn <= 0 || static_cast<std::size_t>(pn) >= sizeof(pat)) return false;

    const char *p = obj;
    while ((p = std::strstr(p, pat)) != nullptr) {
        p += static_cast<std::size_t>(pn);
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
        if (*p != ':') continue;
        ++p;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
        if (*p != '"') return false;
        ++p;
        std::size_t i = 0;
        while (*p && *p != '"') {
            char c = *p++;
            if (c == '\\' && *p) {
                const char esc = *p++;
                switch (esc) {
                    case '"': c = '"'; break;
                    case '\\': c = '\\'; break;
                    case '/': c = '/'; break;
                    case 'n': c = ' '; break;
                    case 'r': c = ' '; break;
                    case 't': c = ' '; break;
                    default: c = esc; break;
                }
            }
            if (i + 1 < cap) out[i++] = c;
        }
        out[i] = '\0';
        return i > 0;
    }
    return false;
}

inline bool parse_station(const char *json_object, Station &out) {
    out = {};
    if (!extract_json_string(json_object, "name", out.name, sizeof(out.name))) return false;
    if (!extract_json_string(json_object, "url_resolved", out.url, sizeof(out.url)) &&
        !extract_json_string(json_object, "url", out.url, sizeof(out.url))) {
        return false;
    }
    if (std::strncmp(out.url, "http://", 7) != 0 && std::strncmp(out.url, "https://", 8) != 0) {
        return false;
    }
    extract_json_string(json_object, "country", out.country, sizeof(out.country));
    extract_json_string(json_object, "state", out.state, sizeof(out.state));
    extract_json_string(json_object, "tags", out.tags, sizeof(out.tags));
    return true;
}

template <typename GetFn>
inline std::size_t fetch_stations_with(const char *url, Station *out, std::size_t max_out, GetFn &&http_get) {
    if (!url || !out || max_out == 0) return 0;
    struct State {
        Station *out;
        std::size_t max_out;
        std::size_t count = 0;
        en_http::JsonObjectStream<1536> stream;
    } state{out, max_out, 0, {}};
    state.stream.target_depth = 1;  // Radio Browser returns a top-level JSON array [{...}, ...]

    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        st->stream.feed(data, len, [&](const char *obj) {
            if (st->count >= st->max_out) return;
            Station item;
            if (parse_station(obj, item)) {
                st->out[st->count++] = item;
            }
        });
        return st->count < st->max_out;
    };
    http_get(url, on_chunk, &state);
    return state.count;
}

#ifdef ESP_PLATFORM
inline std::size_t fetch_stations(const char *url, Station *out, std::size_t max_out,
                                  const en_http::FetchOptions &opts = {}) {
    return fetch_stations_with(url, out, max_out,
                               [&](const char *u, en_http::ChunkFn cb, void *ctx) {
                                   return en_http::stream_get(u, cb, ctx, opts);
                               });
}
#endif

}  // namespace radio_browser
