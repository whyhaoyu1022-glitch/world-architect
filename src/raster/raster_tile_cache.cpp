#include "raster_tile_cache.h"

#include <iterator>
#include <utility>

namespace world_architect::raster {

RasterTileCache::RasterTileCache(std::size_t capacityBytes)
    : capacityBytes_(capacityBytes) {}

const std::vector<double> *RasterTileCache::find(GridCell index) {
    const auto entry = index_.find(keyFor(index));
    if (entry == index_.end()) {
        return nullptr;
    }
    entries_.splice(entries_.begin(), entries_, entry->second);
    return &entry->second->samples;
}

bool RasterTileCache::store(GridCell index, std::vector<double> samples) {
    const auto bytes = samples.capacity() * sizeof(double);
    if (samples.empty() || bytes > capacityBytes_) {
        return false;
    }
    const auto key = keyFor(index);
    if (const auto entry = index_.find(key); entry != index_.end()) {
        remove(entry->second);
    }
    while (residentBytes_ > capacityBytes_ - bytes) {
        remove(std::prev(entries_.end()));
    }

    entries_.push_front(Entry{key, std::move(samples)});
    try {
        index_.emplace(key, entries_.begin());
    } catch (...) {
        entries_.pop_front();
        throw;
    }
    residentBytes_ += bytes;
    return true;
}

std::size_t RasterTileCache::residentBytes() const noexcept {
    return residentBytes_;
}

void RasterTileCache::remove(Entries::iterator entry) {
    residentBytes_ -= entry->samples.capacity() * sizeof(double);
    index_.erase(entry->key);
    entries_.erase(entry);
}

RasterTileCache::Key RasterTileCache::keyFor(GridCell index) {
    return (static_cast<Key>(static_cast<std::uint32_t>(index.column)) << 32) |
           static_cast<std::uint32_t>(index.row);
}

} // namespace world_architect::raster
