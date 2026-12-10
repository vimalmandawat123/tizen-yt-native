#include <cstddef>
#pragma once
#include "media/demuxer.h"

namespace tvcore::media {

class Mp4Demuxer : public IDemuxer {
public:
    explicit Mp4Demuxer(TrackType type, CodecId codec);

    bool feed(const uint8_t* data, size_t size, std::vector<MediaPacket>& out_packets) override;
    void reset() override;
    const TrackConfig& track_config() const override { return config_; }
    const std::vector<SeekEntry>& seek_index() const override { return seek_index_; }

private:
    struct SampleMeta {
        uint32_t size = 0;
        uint32_t duration = 0;
        int32_t cts_offset = 0;
        bool is_keyframe = false;
    };

    void parse_moov(const uint8_t* buf, size_t len);
    void parse_sidx(const uint8_t* buf, size_t len, uint64_t box_end_offset);
    void parse_moof(const uint8_t* buf, size_t len);
    void emit_mdat(const uint8_t* buf, size_t len, std::vector<MediaPacket>& out);

    TrackConfig config_;
    std::vector<SeekEntry> seek_index_;
    std::vector<uint8_t> pending_;
    uint64_t stream_offset_ = 0;

    uint64_t base_decode_time_ = 0;
    uint32_t default_sample_duration_ = 0;
    uint32_t default_sample_size_ = 0;
    std::vector<SampleMeta> current_samples_;
};

} // namespace tvcore::media
