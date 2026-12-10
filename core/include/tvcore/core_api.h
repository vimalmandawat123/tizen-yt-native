#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TVCORE_API __attribute__((visibility("default")))

typedef void (*tvcore_log_cb)(int level, const char* message);

TVCORE_API int tvcore_init(const char* data_dir, tvcore_log_cb log_cb);
TVCORE_API void tvcore_shutdown(void);
TVCORE_API const char* tvcore_version(void);
TVCORE_API void tvcore_free_string(char* ptr);

// InnerTube JSON endpoints (caller must free returned char* with tvcore_free_string)
TVCORE_API char* tvcore_get_home(void);
TVCORE_API char* tvcore_search(const char* query);
TVCORE_API char* tvcore_browse(const char* browse_id, const char* params);
TVCORE_API char* tvcore_get_player(const char* video_id);

// Playback control
TVCORE_API int tvcore_player_start(const char* video_url, int video_codec, const char* audio_url, int audio_codec);
TVCORE_API void tvcore_player_pause(void);
TVCORE_API void tvcore_player_resume(void);
TVCORE_API void tvcore_player_stop(void);
TVCORE_API int64_t tvcore_player_position_ms(void);

// SponsorBlock & Lyrics
TVCORE_API char* tvcore_get_sponsorblock(const char* video_id);
TVCORE_API char* tvcore_get_lyrics(const char* title, const char* artist);

// Google TV OAuth
TVCORE_API char* tvcore_auth_start(void);
TVCORE_API char* tvcore_auth_poll(const char* device_code);
TVCORE_API int tvcore_auth_is_signed_in(void);
TVCORE_API void tvcore_auth_sign_out(void);

#ifdef __cplusplus
}
#endif
