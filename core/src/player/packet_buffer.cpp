#include "player/packet_buffer.h"

namespace tvcore::player {

PacketBuffer::PacketBuffer(size_t max_bytes) : max_bytes_(max_bytes) {}

bool PacketBuffer::push(media::MediaPacket pkt) {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_not_full_.wait(lock, [&]() {
        return aborted_ || (current_bytes_ + pkt.data.size() <= max_bytes_) || queue_.empty();
    });
    if (aborted_) return false;

    current_bytes_ += pkt.data.size();
    queue_.push_back(std::move(pkt));
    cv_not_empty_.notify_one();
    return true;
}

bool PacketBuffer::pop(media::MediaPacket& out) {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_not_empty_.wait(lock, [&]() { return aborted_ || !queue_.empty(); });
    if (aborted_ && queue_.empty()) return false;

    out = std::move(queue_.front());
    queue_.pop_front();
    current_bytes_ -= out.data.size();
    cv_not_full_.notify_one();
    return true;
}

void PacketBuffer::flush() {
    std::lock_guard<std::mutex> lock(mutex_);
    queue_.clear();
    current_bytes_ = 0;
    cv_not_full_.notify_all();
}

void PacketBuffer::abort() {
    std::lock_guard<std::mutex> lock(mutex_);
    aborted_ = true;
    cv_not_full_.notify_all();
    cv_not_empty_.notify_all();
}

void PacketBuffer::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    queue_.clear();
    current_bytes_ = 0;
    aborted_ = false;
}

size_t PacketBuffer::buffered_bytes() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return current_bytes_;
}

} // namespace tvcore::player
