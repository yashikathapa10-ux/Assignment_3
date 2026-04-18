#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <vector>

using std::size_t;
using std::string;
using ull = unsigned long long;

struct CacheLine {
    bool valid = false;
    ull tag = 0;
    ull last_used = 0;
};

class Cache {
public:
    Cache(size_t total_entries, size_t associativity)
        : total_entries_(total_entries),
          associativity_(associativity),
          num_sets_(total_entries / associativity),
          sets_(num_sets_, std::vector<CacheLine>(associativity)),
          time_(0) {}

    bool contains(ull block_number) const {
        const size_t set_index = static_cast<size_t>(block_number % num_sets_);
        const ull tag = block_number / num_sets_;

        for (const auto& line : sets_[set_index]) {
            if (line.valid && line.tag == tag) {
                return true;
            }
        }
        return false;
    }

    void touch(ull block_number) {
        const size_t set_index = static_cast<size_t>(block_number % num_sets_);
        const ull tag = block_number / num_sets_;
        ++time_;

        for (auto& line : sets_[set_index]) {
            if (line.valid && line.tag == tag) {
                line.last_used = time_;
                return;
            }
        }

        throw std::runtime_error("Attempted to update a block that is not in cache.");
    }

    void insert(ull block_number) {
        const size_t set_index = static_cast<size_t>(block_number % num_sets_);
        const ull tag = block_number / num_sets_;
        ++time_;

        for (auto& line : sets_[set_index]) {
            if (!line.valid) {
                line.valid = true;
                line.tag = tag;
                line.last_used = time_;
                return;
            }
        }

        auto victim_it = std::min_element(
            sets_[set_index].begin(),
            sets_[set_index].end(),
            [](const CacheLine& a, const CacheLine& b) {
                return a.last_used < b.last_used;
            }
        );

        victim_it->valid = true;
        victim_it->tag = tag;
        victim_it->last_used = time_;
    }

    bool access(ull block_number) {
        if (contains(block_number)) {
            touch(block_number);
            return true;
        }
        insert(block_number);
        return false;
    }

private:
    size_t total_entries_;
    size_t associativity_;
    size_t num_sets_;
    std::vector<std::vector<CacheLine>> sets_;
    ull time_;
};

enum class MissType {
    None,
    Compulsory,
    Conflict,
    Capacity
};

static bool is_power_of_two(size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}

static string miss_type_to_string(MissType type) {
    switch (type) {
        case MissType::None:
            return "NONE";
        case MissType::Compulsory:
            return "COMPULSORY";
        case MissType::Conflict:
            return "CONFLICT";
        case MissType::Capacity:
            return "CAPACITY";
    }
    return "UNKNOWN";
}

static std::vector<ull> read_addresses(const string& filename) {
    std::ifstream input(filename);
    if (!input) {
        throw std::runtime_error("Could not open input file: " + filename);
    }

    std::vector<ull> addresses;
    ull address = 0;
    while (input >> address) {
        addresses.push_back(address);
    }

    if (!input.eof()) {
        throw std::runtime_error("Input file contains a non-integer token.");
    }

    return addresses;
}

int main(int argc, char* argv[]) {
    try {
        if (!(argc == 4 || argc == 5 || argc == 7)) {
            return 1;
        }

        const size_t num_entries = static_cast<size_t>(std::stoull(argv[1]));
        const size_t associativity = static_cast<size_t>(std::stoull(argv[2]));
        const string input_filename = argv[3];
        const size_t block_words = (argc >= 5) ? static_cast<size_t>(std::stoull(argv[4])) : 1;
        const bool use_l2 = (argc == 7);
        const size_t l2_num_entries = use_l2 ? static_cast<size_t>(std::stoull(argv[5])) : 0;
        const size_t l2_associativity = use_l2 ? static_cast<size_t>(std::stoull(argv[6])) : 0;

        if (!is_power_of_two(num_entries)) {
            throw std::runtime_error("num_entries must be a power of two.");
        }
        if (associativity == 0 || associativity > num_entries || (num_entries % associativity != 0)) {
            throw std::runtime_error("associativity must be positive, no larger than num_entries, and must evenly divide num_entries.");
        }
        if (block_words == 0) {
            throw std::runtime_error("block_words must be positive.");
        }
        if (use_l2) {
            if (!is_power_of_two(l2_num_entries)) {
                throw std::runtime_error("l2_num_entries must be a power of two.");
            }
            if (l2_associativity == 0 || l2_associativity > l2_num_entries || (l2_num_entries % l2_associativity != 0)) {
                throw std::runtime_error("l2_associativity must be positive, no larger than l2_num_entries, and must evenly divide l2_num_entries.");
            }
        }

        const std::vector<ull> addresses = read_addresses(input_filename);

        Cache l1(num_entries, associativity);
        Cache fully_associative_for_classification(num_entries, num_entries);
        std::unordered_set<ull> seen_blocks;

        Cache l2(1, 1);
        if (use_l2) {
            l2 = Cache(l2_num_entries, l2_associativity);
        }

        std::ofstream base_output("cache_sim_output");
        if (!base_output) {
            throw std::runtime_error("Could not create cache_sim_output.");
        }

        const bool write_extra_output = (argc != 4);
        std::ofstream extra_output;
        if (write_extra_output) {
            extra_output.open("cache_sim_extra_credit_output");
            if (!extra_output) {
                throw std::runtime_error("Could not create cache_sim_extra_credit_output.");
            }
        }

        for (ull address : addresses) {
            const ull block_number = address / static_cast<ull>(block_words);

            bool l1_hit = l1.contains(block_number);
            bool l2_hit = false;
            MissType miss_type = MissType::None;

            if (l1_hit) {
                l1.touch(block_number);
            } else {
                const bool first_time_seen = seen_blocks.insert(block_number).second;
                if (first_time_seen) {
                    miss_type = MissType::Compulsory;
                } else if (fully_associative_for_classification.contains(block_number)) {
                    miss_type = MissType::Conflict;
                } else {
                    miss_type = MissType::Capacity;
                }

                if (use_l2) {
                    l2_hit = l2.contains(block_number);
                    if (l2_hit) {
                        l2.touch(block_number);
                    } else {
                        l2.insert(block_number);
                    }
                }

                l1.insert(block_number);
            }

            fully_associative_for_classification.access(block_number);

            const bool overall_hit = use_l2 ? (l1_hit || l2_hit) : l1_hit;
            base_output << address << " : " << (overall_hit ? "HIT" : "MISS") << '\n';

            if (write_extra_output) {
                extra_output << address << " : " << (overall_hit ? "HIT" : "MISS")
                             << " | block=" << block_number
                             << " | L1=" << (l1_hit ? "HIT" : "MISS")
                             << " | L2=" << (use_l2 ? (l2_hit ? "HIT" : "MISS") : "N/A")
                             << " | miss_type=" << miss_type_to_string(miss_type)
                             << '\n';
            }
        }

        return 0;
    } catch (const std::exception&) {
        return 1;
    }
}
