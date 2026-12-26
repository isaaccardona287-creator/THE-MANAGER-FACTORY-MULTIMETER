#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <vector>

namespace tmf
{
/** FIFO estereo de un productor (audio) y un consumidor (interfaz). Sin bloqueos.
    Si esta llena descarta muestras: el audio nunca espera a la interfaz. */
class SpscFifo
{
public:
    using Frame = std::array<float, 2>;

    /** Reserva memoria. Llamar solo cuando ningun hilo la esta usando. */
    void prepare (size_t capacity) { data.assign (capacity + 1, Frame {}); head = 0; tail = 0; }

    bool push (Frame f) noexcept
    {
        const auto h = head.load (std::memory_order_relaxed);
        const auto next = (h + 1) % data.size();
        if (next == tail.load (std::memory_order_acquire)) return false;
        data[h] = f;
        head.store (next, std::memory_order_release);
        return true;
    }

    bool pop (Frame& f) noexcept
    {
        const auto t = tail.load (std::memory_order_relaxed);
        if (t == head.load (std::memory_order_acquire)) return false;
        f = data[t];
        tail.store ((t + 1) % data.size(), std::memory_order_release);
        return true;
    }

private:
    std::vector<Frame> data { Frame {} };
    std::atomic<size_t> head { 0 }, tail { 0 };
};
}
