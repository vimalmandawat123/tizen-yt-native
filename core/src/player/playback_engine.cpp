#include "player/playback_engine.h"
#include "media/mp4_demuxer.h"
#include "media/webm_demuxer.h"

namespace tvcore::player {

namespace {
std::unique_ptr<media::IDemuxer> make_demuxer(media::TrackType type, media::CodecId codec) {
    if (codec == media::CodecId::VP9 || codec == media::CodecId::Opus) {
        return std::make_unique<media::WebmDemuxer>(type, codec);
    }
    return std::make_unique<media::Mp4Demuxer>(type, codec);
}
} // namespace

PlaybackEngine::PlaybackEngine(net::HttpClient& http)
    : http_(http), buffer_(24 * 1024 * 1024) {}

PlaybackEngine::~PlaybackEngine() {
    stop();
}

bool PlaybackEngine::start(const std::string& video_url, media::CodecId video_codec,
                           const std::string& audio_url, media::CodecId audio_codec) {
    stop();
    buffer_.reset();

    auto v_demux = make_demuxer(media::TrackType::Video, video_codec);
    auto a_demux = make_demuxer(media::TrackType::Audio, audio_codec);

    sink_ = create_platform_sink();
    if (!sink_ || !sink_->open(v_demux->track_config(), a_demux->track_config())) {
        return false;
    }

    running_.store(true);
    sink_->play();

    decode_thread_ = std::thread(&PlaybackEngine::decode_loop, this);
    if (!video_url.empty()) {
        video_fetch_thread_ = std::thread(&PlaybackEngine::fetch_loop, this, video_url, std::move(v_demux));
    }
    if (!audio_url.empty()) {
        audio_fetch_thread_ = std::thread(&PlaybackEngine::fetch_loop, this, audio_url, std::move(a_demux));
    }
    return true;
}

void PlaybackEngine::pause() { if (sink_) sink_->pause(); }
void PlaybackEngine::resume() { if (sink_) sink_->play(); }

void PlaybackEngine::stop() {
    running_.store(false);
    buffer_.abort();

    if (video_fetch_thread_.joinable()) video_fetch_thread_.join();
    if (audio_fetch_thread_.joinable()) audio_fetch_thread_.join();
    if (decode_thread_.joinable()) decode_thread_.join();

    if (sink_) {
        sink_->close();
        sink_.reset();
    }
}

int64_t PlaybackEngine::position_ms() const {
    return sink_ ? (sink_->current_position_us() / 1000) : 0;
}

void PlaybackEngine::fetch_loop(std::string url, std::unique_ptr<media::IDemuxer> demuxer) {
    constexpr uint64_t kChunkSize = 512 * 1024;
    uint64_t offset = 0;

    while (running_.load()) {
        std::map<std::string, std::string> headers = {
            {"Range", "bytes=" + std::to_string(offset) + "-" + std::to_string(offset + kChunkSize - 1)}
        };
        auto resp = http_.get(url, headers);
        if (!resp.ok() || resp.body.empty()) break;

        std::vector<media::MediaPacket> pkts;
        demuxer->feed(reinterpret_cast<const uint8_t*>(resp.body.data()), resp.body.size(), pkts);

        for (auto& pkt : pkts) {
            if (!buffer_.push(std::move(pkt))) return;
        }

        offset += resp.body.size();
        if (resp.body.size() < kChunkSize) break;
    }
}

void PlaybackEngine::decode_loop() {
    media::MediaPacket pkt;
    while (running_.load() && buffer_.pop(pkt)) {
        if (sink_) sink_->submit_packet(pkt);
    }
}

} // namespace tvcore::player
