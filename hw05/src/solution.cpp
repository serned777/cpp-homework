#include <exception>
#include <fstream>
#include <iostream>
#include <istream>
#include <iterator>
#include <map>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

class Block {
public:
    std::string data;

    Block() = default;
    Block(const Block&) = delete;
    Block& operator=(const Block&) = delete;
    Block(Block&&) noexcept = default;
    Block& operator=(Block&&) noexcept = default;
};

struct File {
    std::vector<std::shared_ptr<const Block>> blocks;

    std::string text() const {
        std::string result;
        for (const auto& block : blocks) {
            result += block->data;
        }
        return result;
    }
};

struct Dictionary {
    std::map<std::string, std::shared_ptr<const Block>> blocks;

    int bytes() const {
        int total = 0;
        for (const auto& entry : blocks) {
            total += static_cast<int>(entry.first.size());
        }
        return total;
    }
};

struct Archive {
    std::map<std::string, File> files;

    bool exists(const std::string& name) const {
        return files.find(name) != files.end();
    }

    void collect(Dictionary& known) const {
        for (const auto& entry : files) {
            const File& file = entry.second;
            for (const auto& block : file.blocks) {
                known.blocks[block->data] = block;
            }
        }
    }

    void put(const std::string& name, const std::string& data,
             int block_size, const Archive& original) {
        Dictionary known;
        original.collect(known);
        collect(known);

        File file;
        int length = static_cast<int>(data.size());
        int i = 0;
        while (i < length) {
            Block block;
            for (int j = 0; j < block_size && i < length; ++j) {
                block.data += data[i];
                ++i;
            }

            std::string key = block.data;
            if (known.blocks.find(key) == known.blocks.end()) {
                known.blocks[key] = std::make_shared<const Block>(std::move(block));
            }
            file.blocks.push_back(known.blocks.at(key));
        }
        files[name] = file;
    }
};

void solve(std::istream& input, std::ostream& output) {
    int block_size, capacity, count;
    input >> block_size >> capacity >> count;
    Archive archive;

    for (int number = 1; number <= count; ++number) {
        Archive draft = archive;

        int operations;
        input >> operations;
        bool valid = true;
        for (int i = 0; i < operations; ++i) {
            std::string command, name, argument;
            input >> command >> name;
            if (command != "DROP") {
                input >> argument;
            }
            if (!valid) {
                continue;
            }

            if (command == "PUT") {
                if (argument == "-") {
                    argument = "";
                }
                draft.put(name, argument, block_size, archive);
                continue;
            }

            if (!draft.exists(name)) {
                valid = false;
                continue;
            }
            if (command == "DROP") {
                draft.files.erase(name);
            }
            if (command == "CLONE") {
                draft.files[argument] = draft.files.at(name);
            }
            if (command == "APPEND") {
                if (!draft.exists(argument)) {
                    valid = false;
                    continue;
                }
                std::string data = draft.files.at(name).text();
                data += draft.files.at(argument).text();
                draft.put(name, data, block_size, archive);
            }
        }

        std::string decision, status;
        input >> decision;
        Dictionary current;
        draft.collect(current);
        if (decision == "ABORT") {
            status = "ABORT";
        } else if (!valid) {
            status = "ERROR";
        } else if (current.bytes() > capacity) {
            status = "FULL";
        } else {
            archive = draft;
            status = "OK";
        }
        output << "TX " << number << ' ' << status << '\n';
    }

    Dictionary saved;
    archive.collect(saved);
    output << "ARCHIVE " << archive.files.size() << ' '
           << saved.blocks.size() << ' ' << saved.bytes() << '\n';
    for (const auto& entry : archive.files) {
        std::string data = entry.second.text();
        if (data.empty()) {
            data = "-";
        }
        output << entry.first << ' ' << data << '\n';
    }
}

#if !__has_include("solve.hpp")
namespace {
void run(std::istream& source) {
    std::string bytes{std::istreambuf_iterator<char>(source), std::istreambuf_iterator<char>()};
    std::size_t next = 0;
    const std::size_t first = bytes.starts_with("\xEF\xBB\xBF") ? 3 : 0;
    for (std::size_t i = first; i < bytes.size(); ++i) {
        if (bytes[i] == '\r' && i + 1 < bytes.size() && bytes[i + 1] == '\n') continue;
        bytes[next++] = bytes[i];
    }
    bytes.resize(next);
    std::istringstream input(std::move(bytes));
    solve(input, std::cout);
}
}

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: program [input-file]\n";
        return 2;
    }
    try {
        if (argc == 1) {
            run(std::cin);
        } else {
            std::ifstream file(argv[1]);
            if (!file) {
                std::cerr << "Cannot open input file.\n";
                return 2;
            }
            run(file);
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return std::cout ? 0 : 1;
}
#endif
