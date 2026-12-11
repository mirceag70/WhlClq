#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using Setting = std::array<int, 5>;
using Signature = std::array<std::uint64_t, 4>;

constexpr Setting orders{4, 6, 8, 8, 16};
constexpr int states = 4 * 6 * 8 * 8 * 16;

std::vector<std::vector<int>> read_csv(const char* path, const char* header, unsigned width) {
    std::ifstream input(path);
    std::string line;
    if (!std::getline(input, line) || line != header) {
        throw std::runtime_error(std::string("Unexpected header in ") + path);
    }
    std::vector<std::vector<int>> rows;
    while (std::getline(input, line)) {
        std::istringstream parser(line);
        std::vector<int> row;
        std::string cell;
        while (std::getline(parser, cell, ',')) {
            std::size_t consumed = 0;
            const int value = std::stoi(cell, &consumed);
            if (consumed != cell.size()) {
                throw std::runtime_error("Invalid integer field");
            }
            row.push_back(value);
        }
        if (row.size() != width) {
            throw std::runtime_error("Unexpected CSV row width");
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

void check_range(const Setting& setting) {
    for (std::size_t axis = 0; axis < orders.size(); ++axis) {
        if (setting[axis] < 1 || setting[axis] > orders[axis]) {
            throw std::runtime_error("Test setting is outside its alphabet");
        }
    }
}

bool positive(const Setting& state, const Setting& test) {
    for (std::size_t axis = 0; axis < orders.size(); ++axis) {
        if (state[axis] == test[axis]) {
            return false;
        }
    }
    return true;
}

void append_bit(Signature& bits, std::size_t slot) {
    bits[slot / 64] |= std::uint64_t{1} << (slot % 64);
}

}  // namespace

int main(int argc, char** argv) try {
    if (argc != 3) {
        throw std::runtime_error("Usage: verify_robust_readouts seed.csv augmentations.csv");
    }
    const auto seed = read_csv(argv[1], "a,b,c,d,e", 5);
    const auto extension = read_csv(argv[2], "stage,a,b,c,d,e", 6);
    if (seed.size() != 60 || seed.size() + extension.size() > 256) {
        throw std::runtime_error("Test counts are outside the verifier's range");
    }

    std::vector<Setting> schedule;
    for (const auto& row : seed) {
        Setting test{};
        std::copy(row.begin(), row.end(), test.begin());
        check_range(test);
        schedule.push_back(test);
    }
    std::size_t erasure = seed.size();
    int last_stage = 2;
    for (const auto& row : extension) {
        const int stage = row.front();
        if (stage < last_stage || stage > 3) {
            throw std::runtime_error("Expected a stage-two prefix and a stage-three suffix");
        }
        last_stage = stage;
        if (stage == 2) {
            ++erasure;
        }
        Setting test{};
        std::copy(row.begin() + 1, row.end(), test.begin());
        check_range(test);
        schedule.push_back(test);
    }
    if (std::set<Setting>(schedule.begin(), schedule.end()).size() != schedule.size()) {
        throw std::runtime_error("Duplicate tests");
    }

    std::vector<Signature> words(states + 1);
    Setting state{1, 1, 1, 1, 1};
    for (int id = 0; id < states; ++id) {
        for (std::size_t slot = 0; slot < schedule.size(); ++slot) {
            if (positive(state, schedule[slot])) {
                append_bit(words[id], slot);
            }
        }
        for (int axis = 4; axis >= 0; --axis) {
            if (++state[axis] <= orders[axis]) {
                break;
            }
            state[axis] = 1;
        }
    }
    for (std::size_t slot = 0; slot < schedule.size(); ++slot)
        append_bit(words.back(), slot);  // the all-pass healthy state

    Signature prefix{};
    for (std::size_t slot = 0; slot < erasure; ++slot)
        append_bit(prefix, slot);
    int positives2 = static_cast<int>(erasure);
    int positives3 = static_cast<int>(schedule.size());
    for (int id = 0; id < states; ++id) {
        int positive2 = 0, positive3 = 0;
        for (std::size_t word = 0; word < prefix.size(); ++word) {
            positive2 += std::popcount(words[id][word] & prefix[word]);
            positive3 += std::popcount(words[id][word]);
        }
        positives2 = std::min(positives2, positive2);
        positives3 = std::min(positives3, positive3);
    }
    int minimum2 = static_cast<int>(erasure);
    int minimum3 = static_cast<int>(schedule.size());
    int healthy2 = minimum2;
    int healthy3 = minimum3;
    std::uint64_t compared = 0;
    for (int a = 0; a < states; ++a) {
        for (int b = a + 1; b <= states; ++b) {
            int d2 = 0, d3 = 0;
            for (std::size_t word = 0; word < Signature{}.size(); ++word) {
                const std::uint64_t diff = words[a][word] ^ words[b][word];
                d2 += std::popcount(diff & prefix[word]);
                d3 += std::popcount(diff);
            }
            minimum2 = std::min(minimum2, d2);
            minimum3 = std::min(minimum3, d3);
            if (b == states) {
                healthy2 = std::min(healthy2, d2);
                healthy3 = std::min(healthy3, d3);
            }
            ++compared;
        }
    }
    if (compared != std::uint64_t(states) * (states + 1) / 2 || minimum2 < 2 || minimum3 < 3) {
        throw std::runtime_error("The claimed distance or pair count failed verification");
    }
    std::cout << "{\n  \"status\": \"PASS\",\n  \"faulty_states\": " << states
              << ",\n  \"healthy_states\": 1,\n  \"pairs\": " << compared
              << ",\n  \"lengths\": [" << erasure << ", " << schedule.size()
              << "],\n  \"minimum_distances\": [" << minimum2 << ", " << minimum3
              << "],\n  \"minimum_distances_to_healthy\": [" << healthy2 << ", " << healthy3
              << "],\n  \"minimum_positive_answers\": [" << positives2 << ", " << positives3
              << "]\n}\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
