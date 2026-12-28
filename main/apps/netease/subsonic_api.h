#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "en_http_fetch.h"

namespace subsonic {

inline constexpr const char *kApiVersion = "1.16.1";
inline constexpr const char *kClientName = "passport-os";

struct Config {
    char base_url[128] = {};  // e.g. http://navidrome.local:4533
    char user[48] = {};
    char token[48] = {};      // MD5(password + salt) hex token
    char salt[24] = {};       // random salt matching token
};

struct Song {
    char id[48] = {};
    char title[96] = {};
    char artist[64] = {};
    uint32_t duration_sec = 0;
};

struct Playlist {
    char id[48] = {};
    char name[64] = {};
    uint32_t song_count = 0;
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

inline bool build_endpoint_url(const Config &cfg, const char *method, const char *extra_query,
                               char *out, std::size_t cap) {
    if (!cfg.base_url[0] || !cfg.user[0] || !cfg.token[0] || !cfg.salt[0] || !method || !method[0]) {
        return false;
    }
    char u[96] = {};
    char t[96] = {};
    char s[48] = {};
    if (!url_encode(cfg.user, u, sizeof(u)) ||
        !url_encode(cfg.token, t, sizeof(t)) ||
        !url_encode(cfg.salt, s, sizeof(s))) {
        return false;
    }
    std::size_t base_len = std::strlen(cfg.base_url);
    while (base_len > 0 && cfg.base_url[base_len - 1] == '/') --base_len;
    const int n = std::snprintf(
        out, cap, "%.*s/rest/%s.view?u=%s&t=%s&s=%s&v=%s&c=%s&f=json%s%s",
        static_cast<int>(base_len), cfg.base_url, method, u, t, s, kApiVersion, kClientName,
        (extra_query && extra_query[0]) ? "&" : "",
        (extra_query && extra_query[0]) ? extra_query : "");
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool build_ping_url(const Config &cfg, char *out, std::size_t cap) {
    return build_endpoint_url(cfg, "ping", "", out, cap);
}

inline bool build_search_url(const Config &cfg, const char *query, unsigned song_count,
                             char *out, std::size_t cap) {
    if (!query || !query[0]) return false;
    char enc[128] = {};
    if (!url_encode(query, enc, sizeof(enc))) return false;
    char extra[192] = {};
    const int n = std::snprintf(extra, sizeof(extra),
                                "query=%s&songCount=%u&albumCount=0&artistCount=0",
                                enc, song_count);
    if (n <= 0 || static_cast<std::size_t>(n) >= sizeof(extra)) return false;
    return build_endpoint_url(cfg, "search3", extra, out, cap);
}

inline bool build_random_songs_url(const Config &cfg, unsigned size, char *out, std::size_t cap) {
    char extra[32] = {};
    std::snprintf(extra, sizeof(extra), "size=%u", size);
    return build_endpoint_url(cfg, "getRandomSongs", extra, out, cap);
}

inline bool build_playlists_url(const Config &cfg, char *out, std::size_t cap) {
    return build_endpoint_url(cfg, "getPlaylists", "", out, cap);
}

inline bool build_stream_url(const Config &cfg, const char *song_id, char *out, std::size_t cap) {
    if (!song_id || !song_id[0]) return false;
    char enc[96] = {};
    if (!url_encode(song_id, enc, sizeof(enc))) return false;
    char extra[112] = {};
    std::snprintf(extra, sizeof(extra), "id=%s", enc);
    return build_endpoint_url(cfg, "stream", extra, out, cap);
}

inline bool json_string_field(const char *obj, const char *key, char *out, std::size_t cap) {
    if (!obj || !key || !out || cap == 0) return false;
    out[0] = '\0';
    char pat[48] = {};
    const int pn = std::snprintf(pat, sizeof(pat), "\"%s\"", key);
    if (pn <= 0 || static_cast<std::size_t>(pn) >= sizeof(pat)) return false;
    const char *p = std::strstr(obj, pat);
    if (!p) return false;
    p += static_cast<std::size_t>(pn);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p != ':') return false;
    ++p;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p != '"') return false;
    ++p;
    std::size_t i = 0;
    while (*p && *p != '"') {
        char c = *p++;
        if (c == '\\' && *p) {
            const char esc = *p++;
            c = (esc == 'n' || esc == 'r' || esc == 't') ? ' ' : esc;
        }
        if (i + 1 < cap) out[i++] = c;
    }
    out[i] = '\0';
    return i > 0;
}

inline bool parse_song(const char *json_object, Song &out) {
    out = {};
    if (!json_string_field(json_object, "id", out.id, sizeof(out.id))) return false;
    if (!json_string_field(json_object, "title", out.title, sizeof(out.title))) return false;
    json_string_field(json_object, "artist", out.artist, sizeof(out.artist));
    const char *d = std::strstr(json_object, "\"duration\"");
    if (d) {
        d += 10;
        while (*d == ' ' || *d == '\t' || *d == ':') ++d;
        out.duration_sec = static_cast<uint32_t>(std::strtoul(d, nullptr, 10));
    }
    return true;
}

inline bool parse_playlist(const char *json_object, Playlist &out) {
    out = {};
    if (!json_string_field(json_object, "id", out.id, sizeof(out.id))) return false;
    if (!json_string_field(json_object, "name", out.name, sizeof(out.name))) return false;
    const char *sc = std::strstr(json_object, "\"songCount\"");
    if (sc) {
        sc += 11;
        while (*sc == ' ' || *sc == '\t' || *sc == ':') ++sc;
        out.song_count = static_cast<uint32_t>(std::strtoul(sc, nullptr, 10));
    }
    return true;
}

template <typename GetFn>
inline bool ping_with(const Config &cfg, GetFn &&http_get) {
    char url[320] = {};
    if (!build_ping_url(cfg, url, sizeof(url))) return false;
    struct State {
        char buf[512] = {};
        std::size_t used = 0;
    } state;
    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        return en_http::append_chunk_bounded(data, len, st->buf, sizeof(st->buf), st->used);
    };
    if (!http_get(url, on_chunk, &state)) return false;
    return std::strstr(state.buf, "\"status\":\"ok\"") != nullptr ||
           std::strstr(state.buf, "\"status\": \"ok\"") != nullptr;
}

template <typename GetFn>
inline std::size_t fetch_songs_with(const char *url, Song *out, std::size_t max_out, GetFn &&http_get) {
    if (!url || !out || max_out == 0) return 0;
    struct State {
        Song *out;
        std::size_t max_out;
        std::size_t count = 0;
        en_http::JsonObjectStream<1024> stream;
    } state{out, max_out, 0, {}};
    // {"subsonic-response":{"searchResult3":{"song":[{...}]}}} -> depth 4
    // {"subsonic-response":{"randomSongs":{"song":[{...}]}}}   -> depth 4
    state.stream.target_depth = 4;

    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        st->stream.feed(data, len, [&](const char *obj) {
            if (st->count >= st->max_out) return;
            Song s;
            if (parse_song(obj, s)) st->out[st->count++] = s;
        });
        return st->count < st->max_out;
    };
    http_get(url, on_chunk, &state);
    return state.count;
}

template <typename GetFn>
inline std::size_t fetch_playlists_with(const Config &cfg, Playlist *out, std::size_t max_out, GetFn &&http_get) {
    char url[320] = {};
    if (!out || max_out == 0 || !build_playlists_url(cfg, url, sizeof(url))) return 0;
    struct State {
        Playlist *out;
        std::size_t max_out;
        std::size_t count = 0;
        en_http::JsonObjectStream<768> stream;
    } state{out, max_out, 0, {}};
    // {"subsonic-response":{"playlists":{"playlist":[{...}]}}} -> depth 4
    state.stream.target_depth = 4;

    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        st->stream.feed(data, len, [&](const char *obj) {
            if (st->count >= st->max_out) return;
            Playlist pl;
            if (parse_playlist(obj, pl)) st->out[st->count++] = pl;
        });
        return st->count < st->max_out;
    };
    http_get(url, on_chunk, &state);
    return state.count;
}

#ifdef ESP_PLATFORM
inline bool ping(const Config &cfg, const en_http::FetchOptions &opts = {}) {
    return ping_with(cfg, [&](const char *u, en_http::ChunkFn cb, void *ctx) {
        return en_http::stream_get(u, cb, ctx, opts);
    });
}

inline std::size_t fetch_songs(const char *url, Song *out, std::size_t max_out,
                               const en_http::FetchOptions &opts = {}) {
    return fetch_songs_with(url, out, max_out,
                            [&](const char *u, en_http::ChunkFn cb, void *ctx) {
                                return en_http::stream_get(u, cb, ctx, opts);
                            });
}

inline std::size_t fetch_playlists(const Config &cfg, Playlist *out, std::size_t max_out,
                                   const en_http::FetchOptions &opts = {}) {
    return fetch_playlists_with(cfg, out, max_out,
                                [&](const char *u, en_http::ChunkFn cb, void *ctx) {
                                    return en_http::stream_get(u, cb, ctx, opts);
                                });
}
#endif

}  // namespace subsonic
