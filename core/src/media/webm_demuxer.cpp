#include "media/webm_demuxer.h"

namespace tvcore::media {

namespace {
size_t read_vint(const uint8_t* p, size_t avail, uint64_t& value, bool keep_marker) {
    if (avail == 0) return 0;
    uint8_t first = p[0];
    if (first == 0) return 0;

    size_t len = 1;
    uint8_t mask = 0x80;
    while ((first & mask) == 0 && len < 8) {
        mask >>= 1;
        ++len;
    }
    if (len > avail) return 0;

    value = keep_marker ? first : (first & ~mask);
    for (size_t i = 1; i < len; ++i) {
        value = (value << 8) | p[i];
    }
    return len;
}

uint64_t read_uint_be(const uint8_t* p, size_t len) {
    uint64_t v = 0;
    for (size_t i = 0; i < len; ++i) v = (v << 8) | p[i];
    return v;
}
} // namespace

WebmDemuxer::WebmDemuxer(TrackType type, CodecId codec) {
    config_.type = type;
    config_.codec = codec;
    config_.timescale = 1000;
}

void WebmDemuxer::reset() {
    pending_.clear();
    cluster_timecode_ = 0;
}

bool WebmDemuxer::feed(const uint8_t* data, size_t size, std::vector<MediaPacket>& out_packets) {
    pending_.insert(pending_.end(), data, data + size);

    size_t pos = 0;
    while (pos < pending_.size()) {
        uint64_t elem_id = 0, elem_size = 0;
        size_t id_len = read_vint(pending_.data() + pos, pending_.size() - pos, elem_id, true);
        if (id_len == 0) break;
        size_t sz_len = read_vint(pending_.data() + pos + id_len, pending_.size() - pos - id_len, elem_size, false);
        if (sz_len == 0) break;

        size_t header_len = id_len + sz_len;
        if (elem_id == 0x18538067 || elem_id == 0x1F43B675) {
            pos += header_len;
            continue;
        }
        if (pos + header_len + elem_size > pending_.size()) break;

        const uint8_t* payload = pending_.data() + pos + header_len;

        if (elem_id == 0x2AD7B1 && elem_size <= 8) {
            timecode_scale_ns_ = read_uint_be(payload, static_cast<size_t>(elem_size));
        } else if (elem_id == 0xE7 && elem_size <= 8) {
            cluster_timecode_ = read_uint_be(payload, static_cast<size_t>(elem_size));
        } else if (elem_id == 0xA3 && elem_size > 4) {
            uint64_t track_num = 0;
            size_t tlen = read_vint(payload, static_cast<size_t>(elem_size), track_num, false);
            if (tlen > 0 && tlen + 3 <= elem_size) {
                int16_t rel_tc = static_cast<int16_t>((payload[tlen] << 8) | payload[tlen + 1]);
                uint8_t flags = payload[tlen + 2];
                size_t data_off = tlen + 3;

                int64_t abs_tc = static_cast<int64_t>(cluster_timecode_) + rel_tc;
                int64_t pts_us = (abs_tc * static_cast<int64_t>(timecode_scale_ns_)) / 1000;

                MediaPacket pkt;
                pkt.type = config_.type;
                pkt.pts_us = pts_us;
                pkt.dts_us = pts_us;
                pkt.is_keyframe = (flags & 0x80) != 0;
                pkt.data.assign(payload + data_off, payload + elem_size);
                out_packets.push_back(std::move(pkt));
            }
        }
        pos += header_len + static_cast<size_t>(elem_size);
    }

    if (pos > 0) {
        pending_.erase(pending_.begin(), pending_.begin() + static_cast<std::ptrdiff_t>(pos));
    }
    return true;
}

} // namespace tvcore::media
