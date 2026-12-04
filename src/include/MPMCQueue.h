#ifndef LOOM_MPMC_QUEUE_H
#define LOOM_MPMC_QUEUE_H

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

template <typename T>
class MPMCQueue
{
public:
    explicit MPMCQueue(std::size_t capacity)
        : capacity_(capacity),
          mask_(capacity - 1),
          buffer_(capacity)
    {
        if (capacity == 0 || (capacity & mask_) != 0)
        {
            throw std::invalid_argument("MPMCQueue capacity must be a power of two");
        }

        for (std::size_t index = 0; index < capacity_; ++index)
        {
            buffer_[index].sequence.store(index, std::memory_order_relaxed);
        }
        enqueue_position_.store(0, std::memory_order_relaxed);
        dequeue_position_.store(0, std::memory_order_relaxed);
    }

    bool push(const T &value)
    {
        Cell *cell = nullptr;
        std::size_t position =
            enqueue_position_.load(std::memory_order_relaxed);

        for (;;)
        {
            cell = &buffer_[position & mask_];
            const std::size_t sequence =
                cell->sequence.load(std::memory_order_acquire);
            const intptr_t difference =
                static_cast<intptr_t>(sequence) -
                static_cast<intptr_t>(position);

            if (difference == 0)
            {
                if (enqueue_position_.compare_exchange_weak(
                        position,
                        position + 1,
                        std::memory_order_relaxed))
                {
                    break;
                }
            }
            else if (difference < 0)
            {
                return false;
            }
            else
            {
                position =
                    enqueue_position_.load(std::memory_order_relaxed);
            }
        }

        cell->data = value;
        cell->sequence.store(position + 1, std::memory_order_release);
        return true;
    }

    bool pop(T *value)
    {
        if (value == nullptr)
        {
            return false;
        }

        Cell *cell = nullptr;
        std::size_t position =
            dequeue_position_.load(std::memory_order_relaxed);

        for (;;)
        {
            cell = &buffer_[position & mask_];
            const std::size_t sequence =
                cell->sequence.load(std::memory_order_acquire);
            const intptr_t difference =
                static_cast<intptr_t>(sequence) -
                static_cast<intptr_t>(position + 1);

            if (difference == 0)
            {
                if (dequeue_position_.compare_exchange_weak(
                        position,
                        position + 1,
                        std::memory_order_relaxed))
                {
                    break;
                }
            }
            else if (difference < 0)
            {
                return false;
            }
            else
            {
                position =
                    dequeue_position_.load(std::memory_order_relaxed);
            }
        }

        *value = cell->data;
        cell->sequence.store(
            position + mask_ + 1,
            std::memory_order_release);
        return true;
    }

private:
    struct Cell
    {
        std::atomic<std::size_t> sequence;
        T data;
    };

    const std::size_t capacity_;
    const std::size_t mask_;
    std::vector<Cell> buffer_;
    alignas(64) std::atomic<std::size_t> enqueue_position_;
    alignas(64) std::atomic<std::size_t> dequeue_position_;
};

#endif
