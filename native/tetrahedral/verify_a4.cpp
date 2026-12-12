#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {
using Word = unsigned;
using ABC = std::array<unsigned, 3>;
using Perm = std::array<unsigned, 4>;
using Edge = std::array<unsigned, 2>;
using Live = std::array<Word, 240>;
using Footprint = std::bitset<240>;
using Labels = std::array<std::array<unsigned, 16>, 12>;
using Roots = std::array<ABC, 5>;
using Values = std::array<unsigned, 5>;
constexpr std::array<Edge, 6> edges{{{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}}};
constexpr unsigned unseen = 84;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

unsigned cell(const ABC& z) {
    return 60 * z[0] + 10 * z[1] + z[2];
}

ABC point(unsigned z) {
    return {z / 60, (z / 10) % 6, z % 10};
}

struct Group {
    std::vector<Perm> perms;
    std::array<std::array<unsigned, 6>, 12> b{};
    std::array<std::array<unsigned, 12>, 12> product{};
    std::array<unsigned, 12> inverse{};
    std::array<std::array<unsigned, 240>, 12> prefix{};
    Labels d{};
    std::array<Labels, 3> e{};  // 4, 3+1, 1+1+1+1 on the four extra labels.

    Group() {
        Perm p{0, 1, 2, 3};
        do {
            unsigned inversions = 0;
            for (unsigned i = 0; i < 4; ++i) {
                for (unsigned j = i + 1; j < 4; ++j) inversions += p[i] > p[j];
            }
            if (inversions % 2 == 0) perms.push_back(p);
        } while (std::next_permutation(p.begin(), p.end()));
        require(perms.size() == 12 && perms.front() == Perm{0, 1, 2, 3}, "The 12 even permutations");
        for (unsigned g = 0; g < 12; ++g) {
            p = perms[g];
            for (unsigned k = 0; k < edges.size(); ++k) {
                Edge image{p[edges[k][0]], p[edges[k][1]]};
                std::sort(image.begin(), image.end());
                b[g][k] = static_cast<unsigned>(std::find(edges.begin(), edges.end(), image) - edges.begin());
                require(b[g][k] < 6, "Edge image");
            }
            for (unsigned h = 0; h < 12; ++h) {
                Perm composed{};
                for (unsigned i = 0; i < 4; ++i) composed[i] = p[perms[h][i]];
                const auto k = static_cast<unsigned>(std::find(perms.begin(), perms.end(), composed) - perms.begin());
                require(k < 12, "Group composition");
                product[g][h] = k;
                d[g][h] = k;
                for (auto& action : e) action[g][h] = k;
                if (k == 0) inverse[g] = h;
            }
            for (unsigned z = 0; z < 240; ++z) prefix[g][z] = cell(apply(g, point(z)));
            for (unsigned v = 0; v < 4; ++v) {
                e[0][g][12 + v] = 12 + p[v];
                e[2][g][12 + v] = 12 + v;
            }
            for (unsigned t = 1; t <= 3; ++t) {
                // A matching is {0,t} together with the complementary edge.
                const auto a0 = p[0], a1 = p[t];
                const auto target = (a0 == 0 || a1 == 0) ? a0 + a1 : 6 - a0 - a1;
                e[1][g][11 + t] = 11 + target;
            }
            e[1][g][15] = 15;
        }
        for (const auto& action : e) {
            for (unsigned g = 0; g < 12; ++g) {
                for (unsigned h = 0; h < 12; ++h) {
                    for (unsigned v = 0; v < 16; ++v) {
                        require(action[g][action[h][v]] == action[product[g][h]][v],
                                "Label action must respect composition");
                    }
                }
            }
        }
    }

    ABC apply(unsigned g, const ABC& row) const {
        return {perms[g][row[0]], b[g][row[1]],
                row[2] < 8 ? 4 * (row[2] / 4) + perms[g][row[2] % 4] : row[2]};
    }
};

template <std::size_t N>
Live live(const std::array<ABC, N>& rows) {
    std::array<std::array<Word, 10>, 3> equal{};
    for (unsigned r = 0; r < N; ++r) {
        for (unsigned axis = 0; axis < 3; ++axis) equal[axis][rows[r][axis]] |= 1U << r;
    }
    Live result{};
    for (unsigned z = 0; z < result.size(); ++z) {
        const auto x = point(z);
        result[z] = ((1U << N) - 1) ^ (equal[0][x[0]] | equal[1][x[1]] | equal[2][x[2]]);
    }
    return result;
}

struct Core {
    std::array<ABC, 2> roots{};
    std::array<ABC, 24> rows{};
    std::array<std::array<unsigned, 4>, 6> ids{};
    std::array<Live, 6> live_masks{};
    std::array<unsigned, 24> color{};
    Footprint occupied;

    Core(const Group& group, ABC r0, ABC r1) : roots{r0, r1} {
        std::array<unsigned, 6> sizes{};
        for (unsigned root = 0; root < 2; ++root) {
            for (unsigned g = 0; g < 12; ++g) {
                const unsigned f = group.b[g][0], id = 12 * root + g;
                rows[id] = group.apply(g, roots[root]);
                ids[f][sizes[f]++] = id;
            }
        }
        for (unsigned f = 0; f < 6; ++f) {
            require(sizes[f] == 4, "Four rows in each edge class");
            std::array<ABC, 4> block{};
            for (unsigned j = 0; j < 4; ++j) block[j] = rows[ids[f][j]];
            live_masks[f] = live(block);
        }
    }

    bool pack() {
        for (const auto& masks : live_masks) {
            for (unsigned z = 0; z < 240; ++z) {
                if (std::popcount(masks[z]) > 1) continue;
                if (occupied[z]) return false;
                occupied.set(z);
            }
        }
        require(occupied.count() == 144, "Six 24-point footprints");
        return true;
    }

    unsigned missing_edges(const Group& group) {
        std::array<std::bitset<24>, 24> conflict{};
        auto add = [&](unsigned a, unsigned b) {
            conflict[a].set(b);
            conflict[b].set(a);
        };
        for (const auto& block : ids) {
            for (auto a : block) for (auto b : block) if (a != b) add(a, b);
        }
        for (unsigned f = 0; f < 6; ++f) {
            for (unsigned h = f + 1; h < 6; ++h) {
                std::array<unsigned, 8> union_ids{};
                std::copy(ids[f].begin(), ids[f].end(), union_ids.begin());
                std::copy(ids[h].begin(), ids[h].end(), union_ids.begin() + 4);
                for (unsigned z = 0; z < 240; ++z) {
                    const Word mask = live_masks[f][z] | (live_masks[h][z] << 4);
                    require(std::popcount(mask) >= 3, "Disjoint ABC quartet footprints");
                    if (std::popcount(mask) == 3) {
                        for (unsigned i = 0; i < 8; ++i) if (mask & (1U << i)) {
                            for (unsigned j = i + 1; j < 8; ++j) {
                                if (mask & (1U << j)) add(union_ids[i], union_ids[j]);
                            }
                        }
                    }
                }
            }
        }
        unsigned missing = 0;
        for (const auto& neighbors : conflict) missing += 23 - static_cast<unsigned>(neighbors.count());
        if (missing == 0) return 0;
        require(missing == 24, "Unexpected core conflict graph");
        for (unsigned i = 0; i < 12; ++i) {
            require(conflict[i].count() == 22, "Missing edges form a matching");
            unsigned partner = 0;
            for (unsigned j = 0; j < 24; ++j) if (j != i && !conflict[i][j]) partner = j;
            require(partner >= 12 && conflict[partner].count() == 22, "Matching spans the two row orbits");
            color[i] = color[partner] = i;
        }
        for (unsigned g = 0; g < 12; ++g) {
            for (unsigned h = 0; h < 12; ++h) {
                require(color[12 + group.product[g][h]] == group.d[g][color[12 + h]],
                        "The matching induces the regular action");
            }
        }
        for (unsigned f = 0; f < 6; ++f) {
            for (unsigned h = f + 1; h < 6; ++h) {
                std::array<Word, 12> equal{};
                for (unsigned j = 0; j < 4; ++j) {
                    equal[color[ids[f][j]]] |= 1U << j;
                    equal[color[ids[h][j]]] |= 1U << (j + 4);
                }
                for (unsigned z = 0; z < 240; ++z) {
                    const Word mask = live_masks[f][z] | (live_masks[h][z] << 4);
                    for (Word l : equal) for (Word r : equal) {
                        require((mask & ~(l | r)) != 0, "The forced quartet D/E completion must be compatible");
                    }
                }
            }
        }
        return missing / 2;
    }
};

struct Context {
    std::array<unsigned, 10> rows{};
    unsigned length = 0;
    std::vector<Word> masks;
};

bool contexts_for(const Group& group, const Core& core, const Roots& roots,
                  std::vector<Context>& contexts) {
    const auto root_live = live(roots);
    contexts.clear();
    for (unsigned f = 0; f < 18; ++f) {
        if (f == 6) continue;
        Context context;
        context.length = f < 6 ? 9 : 10;
        for (unsigned j = 0; j < 5; ++j) {
            context.rows[j] = 24 + 12 * j;
            if (f < 6) {
                if (j < 4) context.rows[5 + j] = core.ids[f][j];
            } else {
                context.rows[5 + j] = 24 + 12 * j + (f - 6);
            }
        }
        std::bitset<1024> seen;
        for (unsigned z = 0; z < 240; ++z) {
            const Word other = f < 6 ? core.live_masks[f][z] : root_live[group.prefix[group.inverse[f - 6]][z]];
            const Word mask = root_live[z] | (other << 5);
            if (std::popcount(mask) < 3) return false;
            seen.set(mask);
        }
        for (unsigned mask = 0; mask < (1U << context.length); ++mask) {
            if (seen[mask]) context.masks.push_back(mask);
        }
        contexts.push_back(std::move(context));
    }
    return true;
}

struct ColorConstraints {
    const std::array<unsigned, 24>& fixed;
    const Labels& action;
    unsigned alphabet;
    std::array<Word, 5> domain{};
    std::array<std::array<std::array<Word, 16>, 5>, 5> relation{};

    ColorConstraints(const std::array<unsigned, 24>& colors, const Labels& action_, unsigned alphabet_)
        : fixed(colors), action(action_), alphabet(alphabet_) {
        const Word all = (1U << alphabet) - 1;
        domain.fill(all);
        for (auto& v : relation) for (auto& w : v) w.fill(all);
    }

    unsigned color(unsigned row, const Values& values) const {
        return row < 24 ? fixed[row] : action[row % 12][values[(row - 24) / 12]];
    }

    bool different(unsigned a, unsigned b) {
        if (b < a) std::swap(a, b);
        if (b < 24) return fixed[a] != fixed[b];
        const unsigned k = (b - 24) / 12;
        if (a < 24) {
            for (unsigned j = 0; j < alphabet; ++j) {
                if (fixed[a] == action[b % 12][j]) domain[k] &= ~(1U << j);
            }
            return domain[k] != 0;
        }
        const unsigned i = (a - 24) / 12;
        if (i == k) {
            for (unsigned j = 0; j < alphabet; ++j) {
                if (action[a % 12][j] == action[b % 12][j]) domain[i] &= ~(1U << j);
            }
            return domain[i] != 0;
        }
        std::array<unsigned, 16> preimage{};
        for (unsigned j = 0; j < alphabet; ++j) preimage[action[b % 12][j]] = j;
        for (unsigned j = 0; j < alphabet; ++j) {
            const auto v = preimage[action[a % 12][j]];
            relation[i][k][j] &= ~(1U << v);
            relation[k][i][v] &= ~(1U << j);
        }
        return true;
    }
};

template <class Visitor>
void enumerate(const ColorConstraints& restrictions, std::array<Word, 5> domains,
               Word unassigned, Values& values, Visitor& visitor) {
    if (!unassigned) {
        visitor(values);
        return;
    }
    unsigned chosen = 0, size = 17;
    for (unsigned i = 0; i < 5; ++i) if (unassigned & (1U << i)) {
        const auto count = static_cast<unsigned>(std::popcount(domains[i]));
        if (count < size) {
            chosen = i;
            size = count;
        }
    }
    const Word rest = unassigned ^ (1U << chosen);
    for (Word bits = domains[chosen]; bits; bits &= bits - 1) {
        const auto value = static_cast<unsigned>(std::countr_zero(bits));
        values[chosen] = value;
        auto next = domains;
        for (unsigned i = 0; i < 5; ++i) if (rest & (1U << i)) {
            next[i] &= restrictions.relation[chosen][i][value];
        }
        enumerate(restrictions, next, rest, values, visitor);
    }
}

bool d_conflicts(const std::vector<Context>& contexts, ColorConstraints& d) {
    for (const auto& context : contexts) {
        for (Word mask : context.masks) if (std::popcount(mask) == 3) {
            for (Word bits = mask; bits; bits &= bits - 1) {
                const auto i = static_cast<unsigned>(std::countr_zero(bits));
                for (Word others = bits & (bits - 1); others; others &= others - 1) {
                    const auto j = static_cast<unsigned>(std::countr_zero(others));
                    if (!d.different(context.rows[i], context.rows[j])) return false;
                }
            }
        }
    }
    return true;
}

bool residual_after_d(const std::vector<Context>& contexts, const ColorConstraints& d,
                      const Values& values, std::vector<Context>& residuals) {
    residuals.clear();
    for (const auto& old : contexts) {
        std::array<Word, 12> equal{};
        for (unsigned i = 0; i < old.length; ++i) equal[d.color(old.rows[i], values)] |= 1U << i;
        std::bitset<1024> seen;
        for (Word mask : old.masks) {
            for (Word label : equal) {
                const Word residual = mask & ~label;
                if (std::popcount(residual) < 2) return false;
                seen.set(residual);
            }
        }
        Context context{old.rows, old.length, {}};
        for (unsigned mask = 0; mask < (1U << context.length); ++mask) {
            if (seen[mask]) context.masks.push_back(mask);
        }
        residuals.push_back(std::move(context));
    }
    return true;
}

bool e_conflicts(const std::vector<Context>& residuals, ColorConstraints& e) {
    for (const auto& context : residuals) {
        for (Word mask : context.masks) if (std::popcount(mask) == 2) {
            const auto a = static_cast<unsigned>(std::countr_zero(mask));
            const auto b = static_cast<unsigned>(std::countr_zero(mask & (mask - 1)));
            if (!e.different(context.rows[a], context.rows[b])) return false;
        }
    }
    return true;
}

bool e_compatible(const std::vector<Context>& residuals, const ColorConstraints& e, const Values& values) {
    for (const auto& context : residuals) {
        std::array<Word, 16> equal{};
        for (unsigned i = 0; i < context.length; ++i) equal[e.color(context.rows[i], values)] |= 1U << i;
        for (Word mask : context.masks) {
            const auto i = static_cast<unsigned>(std::countr_zero(mask));
            if ((mask & ~equal[e.color(context.rows[i], values)]) == 0) return false;
        }
    }
    return true;
}

struct Counts {
    unsigned cores = 0, k24 = 0, matching = 0, cycle_packings = 0, abc_frames = 0, abc_live = 0;
    unsigned d_colors = 0;
    std::array<unsigned, 3> e_compatible{};
    unsigned min_sum = 3841, max_sum = 0, min_main = 241, min_extra = 241, e_disjoint = 0;
    bool witness = false;
};

void inspect_table(const Group& group, const Core& core, const Roots& roots,
                   const Values& d, const Values& e, unsigned mode, Counts& counts) {
    std::array<std::vector<ABC>, 16> columns;
    for (unsigned row = 0; row < 24; ++row) columns[core.color[row]].push_back(core.rows[row]);
    for (unsigned root = 0; root < 5; ++root) {
        for (unsigned g = 0; g < 12; ++g) {
            columns[group.e[mode][g][e[root]]].push_back(group.apply(g, roots[root]));
        }
    }
    Footprint occupied;
    bool disjoint = true;
    unsigned sum = 0;
    std::array<unsigned, 16> sizes{};
    for (unsigned value = 0; value < 16; ++value) {
        for (unsigned z = 0; z < 240; ++z) {
            const auto x = point(z);
            unsigned uncovered = 0;
            for (ABC r : columns[value]) {
                uncovered += r[0] != x[0] && r[1] != x[1] && r[2] != x[2];
                if (uncovered > 1) break;
            }
            if (uncovered <= 1) {
                ++sizes[value];
                disjoint = disjoint && !occupied[z];
                occupied.set(z);
            }
        }
        sum += sizes[value];
        auto& minimum = value < 12 ? counts.min_main : counts.min_extra;
        minimum = std::min(minimum, sizes[value]);
    }
    ++counts.e_compatible[mode];
    counts.e_disjoint += disjoint;
    counts.min_sum = std::min(counts.min_sum, sum);
    counts.max_sum = std::max(counts.max_sum, sum);
    if (mode == 0 && !counts.witness) {
        std::ofstream out("witness_roots.csv");
        out << "a,b,c,d,e,f\n";
        for (unsigned i = 0; i < 2; ++i) {
            const unsigned v = core.color[12 * i];
            out << core.roots[i][0] << ',' << core.roots[i][1] << ',' << core.roots[i][2]
                << ',' << v << ',' << v << ",0\n";
        }
        for (unsigned i = 0; i < 5; ++i) {
            out << roots[i][0] << ',' << roots[i][1] << ',' << roots[i][2]
                << ',' << d[i] << ',' << e[i] << ",6\n";
        }
        out.flush();
        require(bool(out), "Witness saved");
        counts.witness = true;
        std::ofstream footprints("witness_e_footprints.csv");
        footprints << "e,rows,footprint\n";
        for (unsigned v = 0; v < sizes.size(); ++v) {
            footprints << v << ',' << columns[v].size() << ',' << sizes[v] << '\n';
        }
    }
}

void check_frame(const Group& group, const Core& core, const Roots& roots, Counts& counts) {
    ++counts.abc_frames;
    std::vector<Context> abc;
    if (!contexts_for(group, core, roots, abc)) return;
    ++counts.abc_live;
    ColorConstraints d(core.color, group.d, 12);
    if (!d_conflicts(abc, d)) return;
    Values d_values{};
    auto visit_d = [&](const Values& chosen_d) {
        std::vector<Context> abcd;
        if (!residual_after_d(abc, d, chosen_d, abcd)) return;
        ++counts.d_colors;
        for (unsigned mode = 0; mode < 3; ++mode) {
            ColorConstraints e(core.color, group.e[mode], 16);
            if (!e_conflicts(abcd, e)) continue;
            Values e_values{};
            auto visit_e = [&](const Values& chosen_e) {
                if (e_compatible(abcd, e, chosen_e)) {
                    inspect_table(group, core, roots, chosen_d, chosen_e, mode, counts);
                }
            };
            enumerate(e, e.domain, 31, e_values, visit_e);
        }
    };
    enumerate(d, d.domain, 31, d_values, visit_d);
}

bool pack_cycles(const Group& group, const Core& core, unsigned a,
                 const std::array<unsigned, 3>& b, const std::array<unsigned, 3>& c) {
    auto occupied = core.occupied;
    for (unsigned g = 0; g < 12; ++g) {
        for (unsigned i = 0; i < 3; ++i) for (unsigned j = 0; j < 3; ++j) if (i != j) {
            const auto z = group.prefix[g][cell({a, b[i], c[j]})];
            if (occupied[z]) return false;
            occupied.set(z);
        }
    }
    return true;
}

void complete_cycle(const Group& group, const Core& core, unsigned a,
                    const std::array<unsigned, 3>& b, const std::array<unsigned, 3>& c, Counts& counts) {
    ++counts.cycle_packings;
    std::vector<unsigned> free_a, free_b, free_c;
    for (unsigned i = 0; i < 4; ++i) if (i != a) free_a.push_back(i);
    for (unsigned i = 0; i < 6; ++i) if (std::find(b.begin(), b.end(), i) == b.end()) free_b.push_back(i);
    for (unsigned i = 0; i < 10; ++i) if (std::find(c.begin(), c.end(), i) == c.end()) free_c.push_back(i);
    Roots roots{};
    std::array<unsigned, 3> perm{0, 1, 2};
    do {
        for (unsigned i = 0; i < 3; ++i) roots[i] = {free_a[i], b[perm[i]], c[perm[i]]};
        for (unsigned u : free_b) for (unsigned v : free_b) if (u < v) {
            for (unsigned x : free_c) for (unsigned y : free_c) if (x != y) {
                roots[3] = {a, u, x};
                roots[4] = {a, v, y};
                check_frame(group, core, roots, counts);
            }
        }
    } while (std::next_permutation(perm.begin(), perm.end()));
}

void visit_core(const Group& group, Core& core, Counts& counts) {
    ++counts.cores;
    const auto missing = core.missing_edges(group);
    if (missing == 0) {
        ++counts.k24;
        return;
    }
    ++counts.matching;
    for (unsigned a = 0; a < 4; ++a) {
        for (unsigned b0 = 0; b0 < 6; ++b0) for (unsigned b1 = b0 + 1; b1 < 6; ++b1) {
            for (unsigned b2 = b1 + 1; b2 < 6; ++b2) {
                const std::array<unsigned, 3> b{b0, b1, b2};
                for (unsigned c0 = 0; c0 < 10; ++c0) for (unsigned c1 = 0; c1 < 10; ++c1) if (c1 != c0) {
                    for (unsigned c2 = 0; c2 < 10; ++c2) if (c2 != c0 && c2 != c1) {
                        const std::array<unsigned, 3> c{c0, c1, c2};
                        if (pack_cycles(group, core, a, b, c)) complete_cycle(group, core, a, b, c, counts);
                    }
                }
            }
        }
    }
    std::cerr << "completed matching core " << counts.matching << ", D: " << counts.d_colors
              << ", E: " << std::accumulate(counts.e_compatible.begin(), counts.e_compatible.end(), 0U) << '\n';
}
}  // namespace

int main() {
    try {
        const Group group;
        const auto sigma = static_cast<unsigned>(
            std::find(group.perms.begin(), group.perms.end(), Perm{1, 0, 3, 2}) - group.perms.begin());
        Counts counts;
        unsigned prototypes = 0;
        for (unsigned b0 = 0; b0 < 6; ++b0) if (group.b[sigma][b0] != b0) {
            for (unsigned b1 = 0; b1 < 6; ++b1) {
                if (group.b[sigma][b1] == b1 || b1 == b0 || b1 == group.b[sigma][b0]) continue;
                for (unsigned c0 = 0; c0 < 8; ++c0) for (unsigned c1 = 0; c1 < 8; ++c1) {
                    if (c1 == c0 || c1 == group.apply(sigma, {0, 0, c0})[2]) continue;
                    ++prototypes;
                    Core core(group, {0, b0, c0}, {2, b1, c1});
                    if (core.pack()) visit_core(group, core, counts);
                }
            }
        }
        require(prototypes == 384 && counts.cores == counts.k24 + counts.matching,
                "The full quartet domain and graph outcomes");
        require(counts.abc_frames == 756 * counts.cycle_packings, "All singleton assignments and doubled rows");
        std::cout << "{\n  \"quartet_prototypes\": " << prototypes
                  << ",\n  \"packed_cores\": " << counts.cores
                  << ",\n  \"K24_cores\": " << counts.k24
                  << ",\n  \"matching_complement_cores\": " << counts.matching
                  << ",\n  \"packed_singleton_cycles\": " << counts.cycle_packings
                  << ",\n  \"abc_frames\": " << counts.abc_frames
                  << ",\n  \"abc_frames_at_least_three_left\": " << counts.abc_live
                  << ",\n  \"abcd_tables_at_least_two_left\": " << counts.d_colors
                  << ",\n  \"pair_compatible_by_E_extra_action\": [" << counts.e_compatible[0]
                  << ", " << counts.e_compatible[1] << ", " << counts.e_compatible[2] << "]"
                  << ",\n  \"E_footprint_sum_minimum\": " << counts.min_sum
                  << ",\n  \"E_footprint_sum_maximum\": " << counts.max_sum
                  << ",\n  \"E_main_footprint_minimum\": " << counts.min_main
                  << ",\n  \"E_extra_footprint_minimum\": " << counts.min_extra
                  << ",\n  \"tables_with_disjoint_E_footprints\": " << counts.e_disjoint
                  << ",\n  \"printed_witness_available\": " << (counts.witness ? "true" : "false") << "\n}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
