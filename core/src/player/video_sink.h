#pragma once
#include "media/demuxer.h"
#include <cstdint>
#include <memory>

namespace tvcore::player {

class IVideoSink {
public:
    virtual ~IVideoSink() = default;
    virtual bool open(const media::TrackConfig& video_cfg, const media::TrackConfig& audio_cfg) = 0;
    virtual bool submit_packet(const media::MediaPacket& pkt) = 0;
    virtual void play() = 0;
    virtual void pause() = 0;
    virtual void flush() = 0;
    virtual int64_t current_position_us() = 0;
    virtual void close() = 0;
};

std::unique_ptr<IVideoSink> create_platform_sink();

} // namespace tvcore::player
