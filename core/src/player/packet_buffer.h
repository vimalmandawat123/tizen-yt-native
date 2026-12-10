#pragma once
#include "media/demuxer.h"
#include <condition_variable>
#include <deque>
#include <mutex>

namespace tvcore::player {

class PacketBuffer {
public:
    explicit PacketBuffer(size_t max_bytes = 24 * 1024 * 1024);

    bool push(media::MediaPacket pkt);
    bool pop(media::MediaPacket& out);
    void flush();
    void abort();
    void reset();
    size_t buffered_bytes() const;

private:
    size_t max_bytes_;
    size_t current_bytes_ = 0;
    bool aborted_ = false;
    std::deque<media::MediaPacket> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_not_full_;
    std::condition_variable cv_not_empty_;
};

} // namespace tvcore::player
