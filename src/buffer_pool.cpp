#include "buffer_pool.h"
#include <algorithm>

// ============================================================================
// BufferPool Implementation
// ============================================================================

BufferPool::BufferPool(int num_pages)
    : buffer_size_(num_pages)
    , buffer_(num_pages, -1)  // -1 indicates an empty slot
    , total_io_(0)
    , next_slot_(0)
{
}

void BufferPool::readPage(int page_id) {
    // Check if the page is already in the buffer (cache hit)
    auto it = std::find(buffer_.begin(), buffer_.end(), page_id);
    if (it != buffer_.end()) {
        // Page already in buffer — no I/O needed
        return;
    }

    // Cache miss — perform I/O and load the page
    total_io_++;
    buffer_[next_slot_] = page_id;
    next_slot_ = (next_slot_ + 1) % buffer_size_;
}

void BufferPool::writePage(int page_id) {
    // Writing always incurs an I/O
    total_io_++;

    // Place the page in the buffer
    buffer_[next_slot_] = page_id;
    next_slot_ = (next_slot_ + 1) % buffer_size_;
}

int BufferPool::getTotalIO() const {
    return total_io_;
}

void BufferPool::reset() {
    total_io_ = 0;
    next_slot_ = 0;
    std::fill(buffer_.begin(), buffer_.end(), -1);
}

int BufferPool::getSize() const {
    return buffer_size_;
}
