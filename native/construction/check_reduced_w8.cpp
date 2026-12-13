#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using Point = std::array<unsigned, 6>;
using Mask = std::array<std::uint64_t, 2>;
constexpr Point orders{4, 6, 10, 12, 16, 17};

std::vector<Point> read_tail(const char* path) {
    std::ifstream input(path, std::ios::binary);
    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("Missing table header");
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    if (line != "a,b,c,d,e,f") {
        throw std::runtime_error("Expected a six-coordinate table");
    }

    std::set<Point> distinct;
    std::vector<Point> tail;
    unsigned deleted = 0;
    while (std::getline(input, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream fields(line);
        Point row{};
        for (std::size_t axis = 0; axis < orders.size(); ++axis) {
            const auto upper = orders[axis] + (axis == 5 ? 1U : 0U);
            if (!(fields >> row[axis]) || row[axis] == 0 || row[axis] > upper) {
                throw std::runtime_error("Coordinate outside the full table domain");
            }
        }
        std::string extra;
        if (fields >> extra || !distinct.insert(row).second) {
            throw std::runtime_error("Malformed or duplicate row");
        }
        if (row.back() == 17) {
            ++deleted;
        } else {
            row.back() = std::min(row.back(), 17U);
            tail.push_back(row);
        }
    }
    if (tail.size() != 83 || deleted != 6) {
        throw std::runtime_error("Expected 89 rows and a 6-row deletion");
    }
    return tail;
}

void set_bit(Mask& mask, const std::size_t bit) {
    mask[bit / 64] |= std::uint64_t{1} << (bit % 64);
}
}  // namespace

int main(int argc, char** argv) {
    try {
        if (argc != 2) {
            throw std::runtime_error("Provide the original 89-row CSV");
        }
        const auto probes = read_tail(argv[1]);
        std::array<std::array<Mask, 18>, 6> agreement{};
        Mask active{};
        for (std::size_t r = 0; r < probes.size(); ++r) {
            set_bit(active, r);
            for (std::size_t axis = 0; axis < orders.size(); ++axis) {
                set_bit(agreement[axis][probes[r][axis]], r);
            }
        }

        constexpr unsigned vertices = 4U * 6U * 10U * 12U * 16U * 17U;
        std::vector<Mask> signatures;
        signatures.reserve(vertices);
        unsigned empty = 0;
        for (unsigned index = 0; index < vertices; ++index) {
            Point vertex{};
            unsigned cursor = index;
            Mask scalar{};
            Mask covered{};
            for (std::size_t axis = 0; axis < orders.size(); ++axis) {
                vertex[axis] = 1 + cursor % orders[axis];
                cursor /= orders[axis];
                const auto& mask = agreement[axis][vertex[axis]];
                covered[0] |= mask[0];
                covered[1] |= mask[1];
            }
            for (std::size_t r = 0; r < probes.size(); ++r) {
                const auto& probe = probes[r];
                if (std::equal(vertex.begin(), vertex.end(), probe.begin(),
                               [](unsigned a, unsigned b) { return a != b; })) {
                    set_bit(scalar, r);
                }
            }
            const Mask masked{active[0] ^ covered[0], active[1] ^ covered[1]};
            if (masked != scalar) {
                throw std::runtime_error("Scalar and mask signatures disagree");
            }
            empty += scalar == Mask{};
            signatures.push_back(scalar);
        }

        std::sort(signatures.begin(), signatures.end());
        std::size_t distinct = 0;
        std::size_t shared = 0;
        std::size_t largest = 0;
        std::size_t colliding_pairs = 0;
        std::vector<std::size_t> multiplicity_counts(1, 0);
        for (std::size_t start = 0; start < signatures.size();) {
            const auto next = std::upper_bound(
                signatures.begin() + static_cast<std::ptrdiff_t>(start),
                signatures.end(), signatures[start]);
            const auto end = static_cast<std::size_t>(next - signatures.begin());
            const auto multiplicity = end - start;
            distinct++;
            shared += multiplicity > 1;
            largest = std::max(largest, multiplicity);
            colliding_pairs += multiplicity * (multiplicity - 1) / 2;
            if (multiplicity >= multiplicity_counts.size()) {
                multiplicity_counts.resize(multiplicity + 1);
            }
            multiplicity_counts[multiplicity]++;
            start = end;
        }

        std::cout << "{\n  \"rows\": " << probes.size()
                  << ",\n  \"vertices\": " << signatures.size()
                  << ",\n  \"distinct_signatures\": " << distinct
                  << ",\n  \"shared_signatures\": " << shared
                  << ",\n  \"empty_signatures\": " << empty
                  << ",\n  \"largest_multiplicity\": " << largest
                  << ",\n  \"colliding_vertex_pairs\": " << colliding_pairs
                  << ",\n  \"groups_by_multiplicity\": [";
        for (std::size_t k = 0; k < multiplicity_counts.size(); ++k) {
            std::cout << (k == 0 ? "" : ", ") << multiplicity_counts[k];
        }
        std::cout << "],\n  \"scalar_mask_comparisons\": " << vertices << "\n}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
