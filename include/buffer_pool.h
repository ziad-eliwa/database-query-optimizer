#ifndef BUFFER_POOL_H
#define BUFFER_POOL_H

#include <vector>
#include <string>

/**
 * @brief Simulates a fixed-size buffer pool for page reads/writes.
 *
 * The buffer pool has a configurable number of page slots.
 * It tracks total I/O operations (page reads and writes) to
 * provide a realistic I/O cost metric for query optimization.
 */
class BufferPool {
public:
    /**
     * @brief Construct a BufferPool with the given number of page slots.
     * @param num_pages Number of available buffer pages (default: 3).
     */
    explicit BufferPool(int num_pages = 3);

    /**
     * @brief Simulate reading a page into the buffer pool.
     * @param page_id The page identifier to read.
     */
    void readPage(int page_id);

    /**
     * @brief Simulate writing a page from the buffer pool.
     * @param page_id The page identifier to write.
     */
    void writePage(int page_id);

    /**
     * @brief Get the total number of I/O operations performed.
     * @return Total I/O count (reads + writes).
     */
    int getTotalIO() const;

    /**
     * @brief Reset the I/O counter and clear the buffer.
     */
    void reset();

    /**
     * @brief Get the buffer pool size (number of available pages).
     * @return Buffer pool size.
     */
    int getSize() const;

private:
    int buffer_size_;                // Number of page slots
    std::vector<int> buffer_;        // Simulated buffer pages (stores page IDs)
    int total_io_;                   // Total I/O operations counter
    int next_slot_;                  // Next slot to use (simple round-robin eviction)
};

#endif // BUFFER_POOL_H
