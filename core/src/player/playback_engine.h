#pragma once
#include "net/http_client.h"
#include "player/packet_buffer.h"
#include "player/video_sink.h"

#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace tvcore::player {

class PlaybackEngine {
public:
    explicit PlaybackEngine(net::HttpClient& http);
    ~PlaybackEngine();

    bool start(const std::string& video_url, media::CodecId video_codec,
               const std::string& audio_url, media::CodecId audio_codec);
    void pause();
    void resume();
    void stop();
    int64_t position_ms() const;

private:
    void fetch_loop(std::string url, std::unique_ptr<media::IDemuxer> demuxer);
    void decode_loop();

    net::HttpClient& http_;
    PacketBuffer buffer_;
    std::unique_ptr<IVideoSink> sink_;

    std::atomic<bool> running_{false};
    std::thread video_fetch_thread_;
    std::thread audio_fetch_thread_;
    std::thread decode_thread_;
};

} // namespace tvcore::player
