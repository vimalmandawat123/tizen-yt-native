#include "player/video_sink.h"
#include <dlfcn.h>
#include <cstdint>

namespace tvcore::player {

namespace {
using fn_create_t = void* (*)();
using fn_destroy_t = void (*)(void*);
using fn_play_t = int (*)(void*);
using fn_pause_t = int (*)(void*);
using fn_flush_t = int (*)(void*);
using fn_submit_t = int (*)(void*, int track_type, const uint8_t* data, size_t size, int64_t pts_us, int is_keyframe);
using fn_get_pos_t = int64_t (*)(void*);
} // namespace

class EsPlayerSink : public IVideoSink {
public:
    ~EsPlayerSink() override { close(); }

    bool open(const media::TrackConfig& /*video_cfg*/, const media::TrackConfig& /*audio_cfg*/) override {
        lib_ = dlopen("libesplusplayer.so", RTLD_LAZY);
        if (!lib_) return false;

        fn_create_ = reinterpret_cast<fn_create_t>(dlsym(lib_, "esplusplayer_create"));
        fn_destroy_ = reinterpret_cast<fn_destroy_t>(dlsym(lib_, "esplusplayer_destroy"));
        fn_play_ = reinterpret_cast<fn_play_t>(dlsym(lib_, "esplusplayer_play"));
        fn_pause_ = reinterpret_cast<fn_pause_t>(dlsym(lib_, "esplusplayer_pause"));
        fn_flush_ = reinterpret_cast<fn_flush_t>(dlsym(lib_, "esplusplayer_flush"));
        fn_submit_ = reinterpret_cast<fn_submit_t>(dlsym(lib_, "esplusplayer_submit_es"));
        fn_get_pos_ = reinterpret_cast<fn_get_pos_t>(dlsym(lib_, "esplusplayer_get_pts"));

        if (!fn_create_ || !fn_submit_) {
            close();
            return false;
        }
        handle_ = fn_create_();
        return handle_ != nullptr;
    }

    bool submit_packet(const media::MediaPacket& pkt) override {
        if (!handle_ || !fn_submit_) return false;
        int track = (pkt.type == media::TrackType::Video) ? 0 : 1;
        return fn_submit_(handle_, track, pkt.data.data(), pkt.data.size(), pkt.pts_us, pkt.is_keyframe ? 1 : 0) == 0;
    }

    void play() override { if (handle_ && fn_play_) fn_play_(handle_); }
    void pause() override { if (handle_ && fn_pause_) fn_pause_(handle_); }
    void flush() override { if (handle_ && fn_flush_) fn_flush_(handle_); }
    int64_t current_position_us() override { return (handle_ && fn_get_pos_) ? fn_get_pos_(handle_) : 0; }

    void close() override {
        if (handle_ && fn_destroy_) fn_destroy_(handle_);
        handle_ = nullptr;
        if (lib_) dlclose(lib_);
        lib_ = nullptr;
    }

private:
    void* lib_ = nullptr;
    void* handle_ = nullptr;
    fn_create_t fn_create_ = nullptr;
    fn_destroy_t fn_destroy_ = nullptr;
    fn_play_t fn_play_ = nullptr;
    fn_pause_t fn_pause_ = nullptr;
    fn_flush_t fn_flush_ = nullptr;
    fn_submit_t fn_submit_ = nullptr;
    fn_get_pos_t fn_get_pos_ = nullptr;
};

#ifdef __arm__
std::unique_ptr<IVideoSink> create_platform_sink() {
    return std::make_unique<EsPlayerSink>();
}
#endif

} // namespace tvcore::player
