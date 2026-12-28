#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include "app_locale.h"

namespace qq_catalog {

// Errors that only a new login fixes: "retry" would fail again, so the
// message page offers the QR login instead.
inline constexpr char kLoginRequired[] = PASSPORT_TR("Scan QR to login", "Scan QR to login");
inline constexpr char kLoginExpired[] = PASSPORT_TR("Login expired, rescan", "Login expired, rescan");
// The request never got an answer, as opposed to one the service refused.
inline constexpr char kConnectFailed[] = PASSPORT_TR("QQ Music failed. Retry", "QQ Music failed. Retry");
inline bool needs_login(const char *error) {
    return error && (!std::strcmp(error, kLoginRequired) || !std::strcmp(error, kLoginExpired));
}

constexpr size_t kPageSize = 10;
// Search (voice only): the id is the query; one page of the best matches.
enum class Kind { Hot, Pop, Favorites, Playlists, Playlist, NewSongs, Featured, Guess, Collected, PublicPlaylist, Search };

inline bool lists_playlists(Kind kind) {
    return kind == Kind::Playlists || kind == Kind::Featured || kind == Kind::Collected;
}

struct Item {
    char id[33];
    char title[64];
    char artist[44];
    uint32_t duration;  // seconds
};

struct Page {
    Item items[kPageSize];
    uint8_t count;
    bool more;
};

}  // namespace qq_catalog
