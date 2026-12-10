#include "player/video_sink.h"
#include <atomic>
#include <iostream>

namespace tvcore::player {

class StubSink : public IVideoSink {
public:
    bool open(const media::TrackConfig& video_cfg, const media::TrackConfig& audio_cfg) override {
        std::cerr << "[StubSink] Opened video codec=" << static_cast<int>(video_cfg.codec)
                  << " audio codec=" << static_cast<int>(audio_cfg.codec) << "\n";
        return true;
    }

    bool submit_packet(const media::MediaPacket& pkt) override {
        last_pts_.store(pkt.pts_us);
        ++packet_count_;
        return true;
    }

    void play() override {}
    void pause() override {}
    void flush() override { last_pts_.store(0); }
    int64_t current_position_us() override { return last_pts_.load(); }
    void close() override {}

private:
    std::atomic<int64_t> last_pts_{0};
    uint64_t packet_count_ = 0;
};

#ifndef __arm__
std::unique_ptr<IVideoSink> create_platform_sink() {
    return std::make_unique<StubSink>();
}
#endif

} // namespace tvcore::player
