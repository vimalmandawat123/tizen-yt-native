#include "media/mp4_demuxer.h"
#include <cstring>

namespace tvcore::media {

namespace {
inline uint16_t rd16(const uint8_t* p) {
    return (static_cast<uint16_t>(p[0]) << 8) | p[1];
}
inline uint32_t rd32(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) |
           (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) | p[3];
}
inline uint64_t rd64(const uint8_t* p) {
    return (static_cast<uint64_t>(rd32(p)) << 32) | rd32(p + 4);
}
constexpr uint32_t fourcc(char a, char b, char c, char d) {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(b) << 16) |
           (static_cast<uint32_t>(c) << 8) |
           static_cast<uint32_t>(d);
}
} // namespace

Mp4Demuxer::Mp4Demuxer(TrackType type, CodecId codec) {
    config_.type = type;
    config_.codec = codec;
    if (codec == CodecId::AC3 || codec == CodecId::EAC3) {
        config_.channels = 6;
        config_.passthrough = true;
    }
}

void Mp4Demuxer::reset() {
    pending_.clear();
    current_samples_.clear();
    base_decode_time_ = 0;
}

bool Mp4Demuxer::feed(const uint8_t* data, size_t size, std::vector<MediaPacket>& out_packets) {
    pending_.insert(pending_.end(), data, data + size);

    size_t pos = 0;
    while (pos + 8 <= pending_.size()) {
        uint64_t box_size = rd32(pending_.data() + pos);
        uint32_t box_type = rd32(pending_.data() + pos + 4);
        size_t header_len = 8;

        if (box_size == 1) {
            if (pos + 16 > pending_.size()) break;
            box_size = rd64(pending_.data() + pos + 8);
            header_len = 16;
        }
        if (box_size < header_len || pos + box_size > pending_.size()) {
            break;
        }

        const uint8_t* payload = pending_.data() + pos + header_len;
        size_t payload_len = static_cast<size_t>(box_size - header_len);

        if (box_type == fourcc('m','o','o','v')) {
            parse_moov(payload, payload_len);
        } else if (box_type == fourcc('s','i','d','x')) {
            parse_sidx(payload, payload_len, stream_offset_ + pos + box_size);
        } else if (box_type == fourcc('m','o','o','f')) {
            parse_moof(payload, payload_len);
        } else if (box_type == fourcc('m','d','a','t')) {
            emit_mdat(payload, payload_len, out_packets);
        }

        pos += static_cast<size_t>(box_size);
    }

    if (pos > 0) {
        pending_.erase(pending_.begin(), pending_.begin() + static_cast<std::ptrdiff_t>(pos));
        stream_offset_ += pos;
    }
    return true;
}

void Mp4Demuxer::parse_moov(const uint8_t* buf, size_t len) {
    size_t pos = 0;
    while (pos + 8 <= len) {
        uint32_t sz = rd32(buf + pos);
        uint32_t tp = rd32(buf + pos + 4);
        if (sz < 8 || pos + sz > len) break;

        const uint8_t* payload = buf + pos + 8;
        size_t plen = sz - 8;

        if (tp == fourcc('t','r','a','k') || tp == fourcc('m','d','i','a') ||
            tp == fourcc('m','i','n','f') || tp == fourcc('s','t','b','l')) {
            parse_moov(payload, plen);
        } else if (tp == fourcc('m','d','h','d') && plen >= 16) {
            uint8_t ver = payload[0];
            config_.timescale = (ver == 1 && plen >= 24) ? rd32(payload + 20) : rd32(payload + 12);
        } else if (tp == fourcc('s','t','s','d') && plen >= 16) {
            size_t entry_sz = rd32(payload + 8);
            if (entry_sz > 86 && 8 + entry_sz <= plen) {
                parse_moov(payload + 8 + 86, entry_sz - 86);
            }
        } else if (tp == fourcc('c','o','l','r') && plen >= 10) {
            if (rd32(payload) == fourcc('n','c','l','x')) {
                config_.hdr.color_primaries = rd16(payload + 4);
                uint16_t transfer = rd16(payload + 6);
                config_.hdr.matrix_coeffs = rd16(payload + 8);
                if (transfer == 16) config_.hdr.transfer = HdrTransfer::PqHdr10;
                else if (transfer == 18) config_.hdr.transfer = HdrTransfer::Hlg;
            }
        } else if (tp == fourcc('m','d','c','v') && plen >= 24) {
            config_.hdr.max_luminance = rd32(payload + 16);
            config_.hdr.min_luminance = rd32(payload + 20);
        } else if (tp == fourcc('c','l','l','i') && plen >= 4) {
            config_.hdr.max_cll = rd16(payload);
            config_.hdr.max_fall = rd16(payload + 2);
        }
        pos += sz;
    }
}

void Mp4Demuxer::parse_sidx(const uint8_t* buf, size_t len, uint64_t box_end_offset) {
    if (len < 12) return;
    uint8_t ver = buf[0];
    uint32_t timescale = rd32(buf + 8);
    if (timescale == 0) timescale = config_.timescale;

    size_t p = 12;
    uint64_t earliest_pts = 0;
    uint64_t first_offset = 0;
    if (ver == 0) {
        if (p + 8 > len) return;
        earliest_pts = rd32(buf + p);
        first_offset = rd32(buf + p + 4);
        p += 8;
    } else {
        if (p + 16 > len) return;
        earliest_pts = rd64(buf + p);
        first_offset = rd64(buf + p + 8);
        p += 16;
    }

    if (p + 4 > len) return;
    uint16_t ref_count = rd16(buf + p + 2);
    p += 4;

    seek_index_.clear();
    uint64_t cur_offset = box_end_offset + first_offset;
    uint64_t cur_pts = earliest_pts;

    for (uint16_t i = 0; i < ref_count && p + 12 <= len; ++i) {
        uint32_t ref_sz = rd32(buf + p) & 0x7FFFFFFF;
        uint32_t sub_dur = rd32(buf + p + 4);
        seek_index_.push_back({
            static_cast<int64_t>((cur_pts * 1000000ULL) / timescale),
            cur_offset,
            ref_sz
        });
        cur_offset += ref_sz;
        cur_pts += sub_dur;
        p += 12;
    }
}

void Mp4Demuxer::parse_moof(const uint8_t* buf, size_t len) {
    current_samples_.clear();
    size_t pos = 0;
    while (pos + 8 <= len) {
        uint32_t sz = rd32(buf + pos);
        uint32_t tp = rd32(buf + pos + 4);
        if (sz < 8 || pos + sz > len) break;

        if (tp == fourcc('t','r','a','f')) {
            size_t tpos = pos + 8;
            size_t tend = pos + sz;
            while (tpos + 8 <= tend) {
                uint32_t tsz = rd32(buf + tpos);
                uint32_t ttp = rd32(buf + tpos + 4);
                if (tsz < 8 || tpos + tsz > tend) break;
                const uint8_t* tp_data = buf + tpos + 8;
                size_t tp_len = tsz - 8;

                if (ttp == fourcc('t','f','h','d') && tp_len >= 8) {
                    uint32_t flags = rd32(tp_data) & 0x00FFFFFF;
                    size_t off = 8;
                    if (flags & 0x000001) off += 8;
                    if (flags & 0x000002) off += 4;
                    if ((flags & 0x000008) && off + 4 <= tp_len) { default_sample_duration_ = rd32(tp_data + off); off += 4; }
                    if ((flags & 0x000010) && off + 4 <= tp_len) { default_sample_size_ = rd32(tp_data + off); off += 4; }
                } else if (ttp == fourcc('t','f','d','t') && tp_len >= 8) {
                    uint8_t ver = tp_data[0];
                    base_decode_time_ = (ver == 1 && tp_len >= 12) ? rd64(tp_data + 4) : rd32(tp_data + 4);
                } else if (ttp == fourcc('t','r','u','n') && tp_len >= 8) {
                    uint32_t flags = rd32(tp_data) & 0x00FFFFFF;
                    uint32_t count = rd32(tp_data + 4);
                    size_t off = 8;
                    if (flags & 0x000001) off += 4;
                    if (flags & 0x000004) off += 4;

                    current_samples_.reserve(count);
                    for (uint32_t i = 0; i < count; ++i) {
                        SampleMeta sm;
                        sm.duration = default_sample_duration_;
                        sm.size = default_sample_size_;
                        sm.is_keyframe = (i == 0);
                        if ((flags & 0x000100) && off + 4 <= tp_len) { sm.duration = rd32(tp_data + off); off += 4; }
                        if ((flags & 0x000200) && off + 4 <= tp_len) { sm.size = rd32(tp_data + off); off += 4; }
                        if ((flags & 0x000400) && off + 4 <= tp_len) {
                            uint32_t sf = rd32(tp_data + off);
                            sm.is_keyframe = ((sf & 0x00010000) == 0);
                            off += 4;
                        }
                        if ((flags & 0x000800) && off + 4 <= tp_len) {
                            sm.cts_offset = static_cast<int32_t>(rd32(tp_data + off));
                            off += 4;
                        }
                        current_samples_.push_back(sm);
                    }
                }
                tpos += tsz;
            }
        }
        pos += sz;
    }
}

void Mp4Demuxer::emit_mdat(const uint8_t* buf, size_t len, std::vector<MediaPacket>& out) {
    uint32_t ts = config_.timescale ? config_.timescale : 90000;
    size_t offset = 0;
    uint64_t dts = base_decode_time_;

    for (const auto& sm : current_samples_) {
        if (offset + sm.size > len) break;
        MediaPacket pkt;
        pkt.type = config_.type;
        pkt.dts_us = static_cast<int64_t>((dts * 1000000ULL) / ts);
        pkt.pts_us = static_cast<int64_t>((static_cast<int64_t>(dts) + sm.cts_offset) * 1000000LL / ts);
        pkt.duration_us = static_cast<int64_t>((static_cast<uint64_t>(sm.duration) * 1000000ULL) / ts);
        pkt.is_keyframe = sm.is_keyframe;
        pkt.data.assign(buf + offset, buf + offset + sm.size);
        out.push_back(std::move(pkt));

        offset += sm.size;
        dts += sm.duration;
    }
    current_samples_.clear();
}

} // namespace tvcore::media
