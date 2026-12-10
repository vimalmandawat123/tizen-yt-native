#include <cstddef>
#pragma once
#include <cstdint>
#include <vector>

namespace tvcore::media {

enum class TrackType { Video, Audio };

enum class CodecId {
    Unknown = 0,
    H264 = 1,
    VP9 = 2,
    AV1 = 3,
    AAC = 4,
    Opus = 5,
    AC3 = 6,
    EAC3 = 7
};

enum class HdrTransfer {
    Sdr = 0,
    PqHdr10 = 16,
    Hlg = 18
};

struct HdrMetadata {
    HdrTransfer transfer = HdrTransfer::Sdr;
    uint16_t color_primaries = 1;
    uint16_t matrix_coeffs = 1;
    uint16_t max_cll = 0;
    uint16_t max_fall = 0;
    uint32_t max_luminance = 0;
    uint32_t min_luminance = 0;
    bool is_hdr() const { return transfer == HdrTransfer::PqHdr10 || transfer == HdrTransfer::Hlg; }
};

struct TrackConfig {
    TrackType type = TrackType::Video;
    CodecId codec = CodecId::Unknown;
    uint32_t timescale = 90000;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t sample_rate = 0;
    uint32_t channels = 2;
    bool passthrough = false;
    HdrMetadata hdr;
    std::vector<uint8_t> extradata;
};

struct MediaPacket {
    TrackType type = TrackType::Video;
    int64_t pts_us = 0;
    int64_t dts_us = 0;
    int64_t duration_us = 0;
    bool is_keyframe = false;
    std::vector<uint8_t> data;
};

struct SeekEntry {
    int64_t pts_us = 0;
    uint64_t byte_offset = 0;
    uint32_t byte_size = 0;
};

class IDemuxer {
public:
    virtual ~IDemuxer() = default;
    virtual bool feed(const uint8_t* data, size_t size, std::vector<MediaPacket>& out_packets) = 0;
    virtual void reset() = 0;
    virtual const TrackConfig& track_config() const = 0;
    virtual const std::vector<SeekEntry>& seek_index() const = 0;
};

} // namespace tvcore::media
