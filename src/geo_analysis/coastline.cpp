#include "coastline.h"

#include <array>
#include <cmath>
#include <compare>
#include <map>
#include <utility>

namespace world_architect::geo_analysis {
namespace {
// Each interpolated crossing belongs to a unique grid edge, even at a vertex.
struct Edge {
    int column;
    int row;
    bool vertical;
    auto operator<=>(const Edge &) const = default;
};

struct Crossing {
    CoastPoint point;
    std::vector<Edge> neighbours;
    bool visited = false;
};
using Network = std::map<Edge, Crossing>;

void connect(Network &network, Edge first, Edge second) {
    network.at(first).neighbours.push_back(second);
    network.at(second).neighbours.push_back(first);
}

void contourSquare(Network &network, int x, int y,
                   const std::array<double, 4> &height, double level) {
    const std::array<Edge, 4> edges{
        {{x, y, false}, {x + 1, y, true}, {x, y + 1, false}, {x, y, true}}};
    std::array<Edge, 4> active{};
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        const double a = height[i], b = height[(i + 1) % 4];
        if ((a > level) == (b > level)) {
            continue;
        }
        const Edge edge = edges[i];
        active[count++] = edge;
        if (network.contains(edge)) {
            continue;
        }
        const double from = i < 2 ? a : b, to = i < 2 ? b : a;
        const double span = to - from;
        const double t = std::isfinite(span)
                             ? (level - from) / span
                             : (level / 2 - from / 2) / (to / 2 - from / 2);
        const CoastPoint point{edge.column + (edge.vertical ? 0 : t),
                               edge.row + (edge.vertical ? t : 0)};
        network.emplace(edge, Crossing{point, {}});
    }
    if (count == 2) {
        connect(network, active[0], active[1]);
    } else if (count == 4) {
        // Preserve four-connected land in diagonal saddle cells.
        const int offset = height[0] > level ? 1 : 0;
        connect(network, active[offset], active[offset + 1]);
        connect(network, active[offset + 2], active[(offset + 3) % 4]);
    }
}

std::vector<Coastline> trace(Network &network) {
    std::vector<Coastline> result;
    // Start open chains at their ends before tracing the remaining cycles.
    for (const std::size_t degree : {1u, 2u}) {
        for (auto &[start, node] : network) {
            if (node.visited || node.neighbours.size() != degree) {
                continue;
            }
            Coastline line;
            Edge edge = start;
            std::optional<Edge> previous;
            for (;;) {
                auto &current = network.at(edge);
                if (line.empty() || line.back() != current.point) {
                    line.push_back(current.point);
                }
                if (current.visited) {
                    break;
                }
                current.visited = true;
                if (previous && current.neighbours.size() == 1) {
                    break;
                }
                const auto next = current.neighbours.front() == previous
                                      ? current.neighbours.back()
                                      : current.neighbours.front();
                previous = edge;
                edge = next;
            }
            if (line.size() > 1) {
                result.push_back(std::move(line));
            }
        }
    }
    return result;
}
} // namespace

std::optional<std::vector<Coastline>>
extractCoastlines(raster::RasterSize size, double seaLevelMeters,
                  const ElevationMeters &read) {
    if (!read || size.rows < 2 || size.columns < 2 ||
        !std::isfinite(seaLevelMeters)) {
        return std::nullopt;
    }
    Network network;
    using Row = std::vector<std::optional<double>>;
    Row upper(size.columns), lower(size.columns);
    for (int y = 0; y < size.rows; ++y) {
        for (int x = 0; x < size.columns; ++x) {
            auto value = read({x, y});
            if (value && !std::isfinite(*value)) {
                value.reset();
            }
            lower[x] = value;
            if (x > 0 && y > 0 && upper[x - 1] && upper[x] && lower[x] &&
                lower[x - 1]) {
                contourSquare(
                    network, x - 1, y - 1,
                    {*upper[x - 1], *upper[x], *lower[x], *lower[x - 1]},
                    seaLevelMeters);
            }
        }
        upper.swap(lower);
    }
    return trace(network);
}
} // namespace world_architect::geo_analysis
