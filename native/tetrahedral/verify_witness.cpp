#include <algorithm>
#include <array>
#include <bit>
#include <fstream>
#include <iostream>
#include <numeric>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Row = std::array<unsigned, 6>;
using Perm = std::array<unsigned, 4>;
using Edge = std::array<unsigned, 2>;
constexpr std::array<Edge, 6> edges{{{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}}};
constexpr Row sizes{4, 6, 10, 12, 16, 18};

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

bool differs(const Row& r, const Row& x, unsigned dimensions) {
    for (unsigned j = 0; j < dimensions; ++j) {
        if (r[j] == x[j]) return false;
    }
    return true;
}

std::vector<Row> read_csv(const char* name) {
    std::ifstream in(name);
    std::string line;
    require(bool(std::getline(in, line)) && line == "a,b,c,d,e,f", "Header");
    std::vector<Row> rows;
    while (std::getline(in, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream input(line);
        Row r{};
        for (unsigned i = 0; i < sizes.size(); ++i) {
            require(bool(input >> r[i]) && r[i] < sizes[i], "Root row coordinate");
        }
        std::string extra;
        require(!(input >> extra), "Six fields per row");
        rows.push_back(r);
    }
    require(rows.size() == 7, "Seven rows in the seed");
    return rows;
}

std::vector<Perm> alternating_group() {
    std::vector<Perm> even;
    Perm p{0, 1, 2, 3};
    do {
        unsigned inversions = 0;
        for (unsigned i = 0; i < 4; ++i) for (unsigned j = 0; j < i; ++j) inversions += p[j] > p[i];
        if (inversions % 2 == 0) even.push_back(p);
    } while (std::next_permutation(p.begin(), p.end()));
    return even;
}

std::vector<Row> develop(const std::vector<Row>& roots) {
    const auto group = alternating_group();
    auto mult = [&](Perm g, unsigned index) {
        Perm h = group[index];
        for (auto& vertex : h) vertex = g[vertex];
        return static_cast<unsigned>(std::find(group.begin(), group.end(), h) - group.begin());
    };
    auto edge_image = [&](Perm g, unsigned i) {
        auto e = edges[i];
        for (auto& vertex : e) vertex = g[vertex];
        std::sort(e.begin(), e.end());
        return static_cast<unsigned>(std::find(edges.begin(), edges.end(), e) - edges.begin());
    };
    std::set<Row> distinct;
    for (const auto& r : roots) {
        for (const auto& g : group) {
            const unsigned c = r[2] < 8 ? (r[2] & 4) + g[r[2] % 4] : r[2];
            const unsigned e = r[4] < 12 ? mult(g, r[4]) : 12 + g[r[4] - 12];
            const unsigned f = r[5] < 6 ? edge_image(g, r[5]) : 6 + mult(g, r[5] - 6);
            require(distinct.insert({g[r[0]], edge_image(g, r[1]), c, mult(g, r[3]), e, f}).second,
                    "Seven disjoint orbits");
        }
    }
    require(distinct.size() == 84, "Developed table must have 84 rows");
    return {distinct.begin(), distinct.end()};
}

void dump_row(std::ostream& out, const Row& row) {
    out << '[';
    for (unsigned i = 0; i < row.size(); ++i) out << (i ? ", " : "") << row[i];
    out << ']';
}
}  // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Supply the witness roots");
        const auto rows = develop(read_csv(argv[1]));
        std::array<unsigned, 18> profile{};
        for (const auto& r : rows) ++profile[r[5]];
        for (unsigned f = 0; f < 18; ++f) require(profile[f] == (f < 6 ? 4U : 5U), "F profile");

        unsigned min_live = 18, vertices = 0;
        for (unsigned a = 0; a < 4; ++a) for (unsigned b = 0; b < 6; ++b) {
            for (unsigned c = 0; c < 10; ++c) for (unsigned d = 0; d < 12; ++d) {
                for (unsigned e = 0; e < 16; ++e) {
                    const Row vertex{a, b, c, d, e, 0};
                    unsigned live = 0;
                    for (const auto& r : rows) if (differs(r, vertex, 5)) live |= 1U << r[5];
                    min_live = std::min(min_live, static_cast<unsigned>(std::popcount(live)));
                    ++vertices;
                }
            }
        }
        require(vertices == 46080 && min_live >= 17, "Every pair of F classes totally dominates");

        std::array<unsigned, 16> footprint_sizes{};
        std::optional<std::array<Row, 2>> collision;
        for (unsigned a = 0; a < 4; ++a) for (unsigned b = 0; b < 6; ++b) for (unsigned c = 0; c < 10; ++c) {
            const Row prefix{a, b, c, 0, 0, 0};
            std::array<unsigned, 16> surviving{};
            std::array<Row, 16> last{};
            for (const auto& row : rows) {
                if (differs(row, prefix, 3)) {
                    ++surviving[row[4]];
                    last[row[4]] = row;
                }
            }
            unsigned first = 16;
            for (unsigned e = 0; e < 16; ++e) if (surviving[e] <= 1) {
                ++footprint_sizes[e];
                if (first < 16 && !collision) {
                    const Row x{a, b, c, last[first][3], first, last[e][5]};
                    const Row y{a, b, c, last[first][3], e, last[e][5]};
                    collision = std::array<Row, 2>{x, y};
                }
                first = e;
            }
        }
        require(collision.has_value(), "Expected an overlap of E footprints");
        unsigned signature_size = 0;
        for (const auto& r : rows) {
            const bool x = differs(r, (*collision)[0], 6);
            const bool y = differs(r, (*collision)[1], 6);
            require(x == y, "Literal collision in all 84 bits");
            signature_size += x;
        }

        std::cout << "{\n  \"rows\": 84,\n  \"F_prefixes_checked\": " << vertices
                  << ",\n  \"minimum_live_F_classes\": " << min_live
                  << ",\n  \"E_footprint_sum\": " << std::accumulate(footprint_sizes.begin(), footprint_sizes.end(), 0U)
                  << ",\n  \"E_footprints\": [";
        for (unsigned e = 0; e < footprint_sizes.size(); ++e) {
            std::cout << (e ? ", " : "") << footprint_sizes[e];
        }
        std::cout << "],\n  \"colliding_vertices\": [";
        dump_row(std::cout, (*collision)[0]);
        std::cout << ", ";
        dump_row(std::cout, (*collision)[1]);
        std::cout << "],\n  \"shared_signature_size\": " << signature_size << "\n}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
