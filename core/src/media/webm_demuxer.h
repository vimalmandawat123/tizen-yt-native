#pragma once
#include "media/demuxer.h"

namespace tvcore::media {

class WebmDemuxer : public IDemuxer {
public:
    explicit WebmDemuxer(TrackType type, CodecId codec);

    bool feed(const uint8_t* data, size_t size, std::vector<MediaPacket>& out_packets) override;
    void reset() override;
    const TrackConfig& track_config() const override { return config_; }
    const std::vector<SeekEntry>& seek_index() const override { return seek_index_; }

private:
    TrackConfig config_;
    std::vector<SeekEntry> seek_index_;
    std::vector<uint8_t> pending_;
    uint64_t timecode_scale_ns_ = 1000000;
    uint64_t cluster_timecode_ = 0;
};

} // namespace tvcore::media
