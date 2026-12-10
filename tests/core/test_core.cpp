#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>

#include "media/mp4_demuxer.h"
#include "player/packet_buffer.h"
#include "yt/parsers/feed_parser.h"

#include <vector>

namespace {
void append_be32(std::vector<uint8_t>& buf, uint32_t v) {
    buf.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
    buf.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
    buf.push_back(static_cast<uint8_t>(v & 0xFF));
}
void append_fourcc(std::vector<uint8_t>& buf, const char cc[4]) {
    buf.insert(buf.end(), cc, cc + 4);
}
} // namespace

TEST_CASE("PacketBuffer enforces FIFO order, flush, and abort", "[buffer]") {
    tvcore::player::PacketBuffer buf(1024);

    tvcore::media::MediaPacket p1;
    p1.pts_us = 1000;
    p1.data = {1, 2, 3, 4};

    tvcore::media::MediaPacket p2;
    p2.pts_us = 2000;
    p2.data = {5, 6, 7, 8};

    REQUIRE(buf.push(std::move(p1)));
    REQUIRE(buf.push(std::move(p2)));
    REQUIRE(buf.buffered_bytes() == 8);

    tvcore::media::MediaPacket out;
    REQUIRE(buf.pop(out));
    REQUIRE(out.pts_us == 1000);
    REQUIRE(buf.buffered_bytes() == 4);

    buf.flush();
    REQUIRE(buf.buffered_bytes() == 0);

    buf.abort();
    REQUIRE_FALSE(buf.pop(out));
}

TEST_CASE("Mp4Demuxer extracts packets from moof + mdat", "[demuxer]") {
    tvcore::media::Mp4Demuxer demux(tvcore::media::TrackType::Video, tvcore::media::CodecId::H264);

    std::vector<uint8_t> tfhd;
    append_be32(tfhd, 16);
    append_fourcc(tfhd, "tfhd");
    append_be32(tfhd, 0);
    append_be32(tfhd, 1);

    std::vector<uint8_t> tfdt;
    append_be32(tfdt, 16);
    append_fourcc(tfdt, "tfdt");
    append_be32(tfdt, 0);
    append_be32(tfdt, 9000);

    std::vector<uint8_t> trun;
    append_be32(trun, 24);
    append_fourcc(trun, "trun");
    append_be32(trun, 0x000300);
    append_be32(trun, 1);
    append_be32(trun, 3000);
    append_be32(trun, 4);

    std::vector<uint8_t> traf;
    append_be32(traf, static_cast<uint32_t>(8 + tfhd.size() + tfdt.size() + trun.size()));
    append_fourcc(traf, "traf");
    traf.insert(traf.end(), tfhd.begin(), tfhd.end());
    traf.insert(traf.end(), tfdt.begin(), tfdt.end());
    traf.insert(traf.end(), trun.begin(), trun.end());

    std::vector<uint8_t> stream;
    append_be32(stream, static_cast<uint32_t>(8 + traf.size()));
    append_fourcc(stream, "moof");
    stream.insert(stream.end(), traf.begin(), traf.end());

    append_be32(stream, 12);
    append_fourcc(stream, "mdat");
    stream.insert(stream.end(), {0xDE, 0xAD, 0xBE, 0xEF});

    std::vector<tvcore::media::MediaPacket> pkts;
    REQUIRE(demux.feed(stream.data(), stream.size(), pkts));
    REQUIRE(pkts.size() == 1);
    REQUIRE(pkts[0].data == std::vector<uint8_t>({0xDE, 0xAD, 0xBE, 0xEF}));
    REQUIRE(pkts[0].pts_us == 100000);
    REQUIRE(pkts[0].is_keyframe);
}

TEST_CASE("FeedParser normalizes YouTube TV tileRenderer shelves", "[parser]") {
    nlohmann::json sample = {
        {"contents", {
            {"shelfRenderer", {
                {"title", {{"simpleText", "Recommended"}}},
                {"content", {
                    {"tileRenderer", {
                        {"contentId", "dQw4w9WgXcQ"},
                        {"metadata", {
                            {"tileMetadataRenderer", {
                                {"title", {{"simpleText", "Test Video"}}},
                                {"lines", {{{"lineRenderer", {{"items", {{{"lineItemRenderer", {{"text", {{"simpleText", "Test Channel"}}}}}}}}}}}}}
                            }}
                        }},
                        {"header", {
                            {"tileHeaderRenderer", {
                                {"thumbnail", {{"thumbnails", {{{"url", "https://i.ytimg.com/vi/dQw4w9WgXcQ/hqdefault.jpg"}}}}}}
                            }}
                        }}
                    }}
                }}
            }}
        }}
    };

    auto parsed = tvcore::yt::parse_feed_shelves(sample);
    REQUIRE(parsed.contains("shelves"));
    REQUIRE(parsed["shelves"].size() == 1);
    REQUIRE(parsed["shelves"][0]["title"] == "Recommended");
    REQUIRE(parsed["shelves"][0]["items"][0]["videoId"] == "dQw4w9WgXcQ");
    REQUIRE(parsed["shelves"][0]["items"][0]["channel"] == "Test Channel");
}
