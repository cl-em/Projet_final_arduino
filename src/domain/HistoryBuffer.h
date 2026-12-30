#ifndef HISTORY_BUFFER_H
#define HISTORY_BUFFER_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

struct HistoryPoint {
    float value = 0.0f;
    bool valid = false;
    uint64_t measuredAtMs = 0;
    std::string isoTimestamp; // Vide si horloge NTP non synchronisee
};

/**
 * @brief Tampon circulaire (ring buffer) a taille bornee conservant l'historique
 * des mesures directement sur la carte ESP32 meme lorsque l'application cliente
 * est fermee (support natif du Bonus G1 et de la partie E1).
 */
class HistoryBuffer {
private:
    size_t capacity_;
    std::vector<HistoryPoint> buffer_;
    size_t head_;
    size_t count_;

public:
    explicit HistoryBuffer(size_t capacity = 360)
        : capacity_(capacity > 0 ? capacity : 1),
          buffer_(capacity_),
          head_(0),
          count_(0) {}

    void push(const HistoryPoint& point) {
        buffer_[head_] = point;
        head_ = (head_ + 1) % capacity_;
        if (count_ < capacity_) {
            ++count_;
        }
    }

    void clear() {
        head_ = 0;
        count_ = 0;
    }

    size_t size() const { return count_; }
    size_t capacity() const { return capacity_; }
    bool empty() const { return count_ == 0; }

    /**
     * @brief Retourne les mesures dans l'ordre chronologique (de la plus ancienne a la plus recente),
     * filtrees par timestamp minimal optionnel (sinceMs) et limitees aux `maxPoints` plus recentes.
     */
    std::vector<HistoryPoint> query(uint64_t sinceMs = 0, size_t maxPoints = 0) const {
        std::vector<HistoryPoint> filtered;
        if (count_ == 0) {
            return filtered;
        }

        filtered.reserve(count_);
        const size_t oldestIdx = (head_ + capacity_ - count_) % capacity_;

        for (size_t i = 0; i < count_; ++i) {
            const size_t idx = (oldestIdx + i) % capacity_;
            const HistoryPoint& pt = buffer_[idx];
            if (pt.measuredAtMs >= sinceMs) {
                filtered.push_back(pt);
            }
        }

        if (maxPoints > 0 && filtered.size() > maxPoints) {
            filtered.erase(filtered.begin(), filtered.end() - static_cast<std::ptrdiff_t>(maxPoints));
        }

        return filtered;
    }
};

#endif // HISTORY_BUFFER_H
