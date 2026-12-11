#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using Word = std::uint64_t;
using Row = std::array<int, 5>;

constexpr Row sizes{4, 6, 8, 8, 16};
constexpr int state_count = 4 * 6 * 8 * 8 * 16;
constexpr int candidate_words = state_count / 64;

struct Pair {
    std::uint16_t left;
    std::uint16_t right;
    std::uint8_t distance;
};

int row_index(const Row& row) {
    int index = 0;
    for (std::size_t axis = 0; axis < sizes.size(); ++axis) {
        index = index * sizes[axis] + row[axis];
    }
    return index;
}

std::vector<Row> read_base(const char* name) {
    std::ifstream input(name);
    std::string line;
    std::getline(input, line);
    if (line != "a,b,c,d,e") {
        throw std::runtime_error("Expected the five-coordinate seed CSV");
    }
    std::vector<Row> rows;
    while (std::getline(input, line)) {
        std::replace(line.begin(), line.end(), ',', ' ');
        std::istringstream parser(line);
        Row row{};
        for (std::size_t axis = 0; axis < row.size(); ++axis) {
            if (!(parser >> row[axis]) || row[axis] < 1 || row[axis] > sizes[axis]) {
                throw std::runtime_error("Invalid seed row");
            }
            --row[axis];
        }
        std::string extra;
        if (parser >> extra) {
            throw std::runtime_error("Extra seed coordinate");
        }
        rows.push_back(row);
    }
    if (rows.size() != 60) {
        throw std::runtime_error("Expected sixty seed rows");
    }
    return rows;
}

std::vector<Row> rows_in_order() {
    std::vector<Row> rows;
    rows.reserve(state_count);
    for (int a = 0; a < sizes[0]; ++a)
        for (int b = 0; b < sizes[1]; ++b)
            for (int c = 0; c < sizes[2]; ++c)
                for (int d = 0; d < sizes[3]; ++d)
                    for (int e = 0; e < sizes[4]; ++e)
                        rows.push_back({a, b, c, d, e});
    return rows;
}

std::vector<Word> adjacency_to_candidates(const std::vector<Row>& states) {
    using AxisMasks = std::vector<std::array<Word, candidate_words>>;
    std::array<AxisMasks, 5> equal;
    for (std::size_t axis = 0; axis < sizes.size(); ++axis)
        equal[axis].resize(sizes[axis]);
    for (int q = 0; q < state_count; ++q) {
        for (std::size_t axis = 0; axis < sizes.size(); ++axis)
            equal[axis][states[q][axis]][q / 64] |= Word{1} << (q % 64);
    }

    std::vector<Word> adjacency(std::size_t(state_count + 1) * candidate_words);
    for (int x = 0; x < state_count; ++x) {
        Word* row = adjacency.data() + std::size_t(x) * candidate_words;
        for (int i = 0; i < candidate_words; ++i) {
            Word matches = 0;
            for (std::size_t axis = 0; axis < sizes.size(); ++axis)
                matches |= equal[axis][states[x][axis]][i];
            row[i] = ~matches;
        }
    }
    std::fill_n(adjacency.data() + std::size_t(state_count) * candidate_words,
                candidate_words, ~Word{0});
    return adjacency;
}

std::vector<Pair> deficient_pairs(const std::vector<Word>& adjacency,
                                  const std::vector<int>& base) {
    std::vector<Word> signatures(state_count + 1);
    for (int x = 0; x <= state_count; ++x) {
        const Word* row = adjacency.data() + std::size_t(x) * candidate_words;
        for (std::size_t j = 0; j < base.size(); ++j) {
            const int q = base[j];
            if ((row[q / 64] >> (q % 64)) & 1)
                signatures[x] |= Word{1} << j;
        }
    }
    std::array<std::size_t, 4> count{};
    std::vector<Pair> pairs;
    for (int x = 0; x < state_count; ++x) {
        for (int y = x + 1; y <= state_count; ++y) {
            const int distance = std::popcount(signatures[x] ^ signatures[y]);
            if (distance < 3) {
                ++count[distance];
                pairs.push_back({static_cast<std::uint16_t>(x),
                                 static_cast<std::uint16_t>(y),
                                 static_cast<std::uint8_t>(distance)});
            }
        }
    }
    std::cout << "Base distances 0,1,2: " << count[0] << ',' << count[1]
              << ',' << count[2] << std::endl;
    if (count[0] != 0) {
        throw std::runtime_error("Base seed does not separate the state space");
    }
    return pairs;
}

std::vector<Word> coverage_by_candidate(const std::vector<Word>& adjacency,
                                        const std::vector<Pair>& pairs,
                                        std::size_t words) {
    const std::size_t cells = state_count * words;
    constexpr std::size_t max_bytes = std::size_t{6} << 30;
    if (cells > max_bytes / sizeof(Word)) {
        throw std::runtime_error("Coverage table would exceed the search budget");
    }
    std::vector<Word> coverage(cells);
    for (int group = 0; group < candidate_words; ++group) {
        for (std::size_t p = 0; p < pairs.size(); ++p) {
            const auto [x, y, _] = pairs[p];
            Word mask = adjacency[std::size_t(x) * candidate_words + group]
                      ^ adjacency[std::size_t(y) * candidate_words + group];
            const Word p_bit = Word{1} << (p % 64);
            while (mask != 0) {
                const int q = group * 64 + std::countr_zero(mask);
                coverage[std::size_t(q) * words + p / 64] |= p_bit;
                mask &= mask - 1;
            }
        }
    }
    std::cout << "Coverage matrix bytes: " << cells * sizeof(Word) << std::endl;
    return coverage;
}

template <typename Visitor>
void each_hit(const Word* row, std::size_t words, Visitor visit) {
    for (std::size_t word = 0; word < words; ++word) {
        Word hits = row[word];
        while (hits != 0) {
            visit(word * 64 + std::countr_zero(hits));
            hits &= hits - 1;
        }
    }
}

void extend_to_distance(int target, const std::vector<Pair>& pairs,
                        const std::vector<Word>& coverage, std::size_t words,
                        std::vector<bool>& used, std::vector<int>& added) {
    const std::size_t keep_prefix = added.size();
    std::vector<int> distances(pairs.size());
    for (std::size_t p = 0; p < pairs.size(); ++p)
        distances[p] = pairs[p].distance;
    for (int q : added)
        each_hit(coverage.data() + q * words, words, [&](std::size_t p) { ++distances[p]; });

    std::vector<Word> active(words);
    for (std::size_t p = 0; p < pairs.size(); ++p)
        if (distances[p] < target)
            active[p / 64] |= Word{1} << (p % 64);

    while (true) {
        std::vector<std::size_t> live_words;
        for (std::size_t word = 0; word < words; ++word)
            if (active[word] != 0)
                live_words.push_back(word);
        if (live_words.empty()) {
            break;
        }
        int best_score = 0;
        int best_q = -1;
        for (int q = 0; q < state_count; ++q) {
            if (used[q]) {
                continue;
            }
            const Word* row = coverage.data() + q * words;
            int score = 0;
            for (auto word : live_words)
                score += std::popcount(row[word] & active[word]);
            if (score > best_score) {
                best_score = score;
                best_q = q;
            }
        }
        if (best_q < 0) {
            throw std::runtime_error("No unused test distinguishes an outstanding pair");
        }
        added.push_back(best_q);
        used[best_q] = true;
        each_hit(coverage.data() + best_q * words, words, [&](std::size_t p) {
            if (++distances[p] == target)
                active[p / 64] &= ~(Word{1} << (p % 64));
        });
    }

    for (std::size_t i = added.size(); i-- > keep_prefix;) {
        const int q = added[i];
        const Word* row = coverage.data() + q * words;
        bool removable = true;
        each_hit(row, words, [&](std::size_t p) {
            if (distances[p] == target)
                removable = false;
        });
        if (removable) {
            each_hit(row, words, [&](std::size_t p) { --distances[p]; });
            used[q] = false;
            added.erase(added.begin() + i);
        }
    }
    std::cout << "Distance " << target << " length: " << 60 + added.size() << std::endl;
}

}  // namespace

int main(int argc, char** argv) try {
    if (argc != 3) {
        throw std::runtime_error("Usage: search_robust_readouts seed.csv augmentations.csv");
    }
    const auto base_rows = read_base(argv[1]);
    const auto states = rows_in_order();
    std::vector<int> base;
    std::vector<bool> used(state_count, false);
    for (const auto& row : base_rows) {
        const int q = row_index(row);
        if (used[q]) {
            throw std::runtime_error("Repeated base row");
        }
        base.push_back(q);
        used[q] = true;
    }
    const auto adjacency = adjacency_to_candidates(states);
    const auto pairs = deficient_pairs(adjacency, base);
    const std::size_t words = (pairs.size() + 63) / 64;
    const auto coverage = coverage_by_candidate(adjacency, pairs, words);
    std::vector<int> added;
    extend_to_distance(2, pairs, coverage, words, used, added);
    const std::size_t erasure_count = added.size();
    extend_to_distance(3, pairs, coverage, words, used, added);

    std::ofstream output(argv[2]);
    output << "stage,a,b,c,d,e\n";
    for (std::size_t i = 0; i < added.size(); ++i) {
        output << (i < erasure_count ? 2 : 3);
        for (const int value : states[added[i]])
            output << ',' << value + 1;
        output << '\n';
    }
    if (!output) {
        throw std::runtime_error("Could not write the augmentation");
    }
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
