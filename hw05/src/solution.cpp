#include <istream>
#include <map>
#include <memory>
#include <ostream>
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

    void add_block(File& file, Block& block) {
        std::string key = block.data;
        if (blocks.find(key) == blocks.end()) {
            blocks[key] = std::make_shared<const Block>(std::move(block));
        }
        file.blocks.push_back(blocks.at(key));
    }

    int bytes() const {
        int total = 0;
        for (const auto& [data, block] : blocks) {
            total += static_cast<int>(data.size());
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
        for (const auto& [name, file] : files) {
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
        for (int start = 0; start < length; start += block_size) {
            int end = start + block_size;
            if (end > length) {
                end = length;
            }

            Block block;
            for (int i = start; i < end; ++i) {
                block.data += data[i];
            }
            known.add_block(file, block);
        }
        files[name] = file;
    }
};

struct Operation {
    std::string command;
    std::string name;
    std::string argument;
};

Operation read_operation(std::istream& input) {
    Operation operation;
    input >> operation.command >> operation.name;
    if (operation.command != "DROP") {
        input >> operation.argument;
    }
    return operation;
}

bool execute(const Operation& operation, Archive& draft, const Archive& original,
             int block_size) {
    const std::string& name = operation.name;

    if (operation.command == "PUT") {
        std::string data = operation.argument;
        if (data == "-") {
            data = "";
        }
        draft.put(name, data, block_size, original);
        return true;
    }

    if (!draft.exists(name)) {
        return false;
    }

    if (operation.command == "DROP") {
        draft.files.erase(name);
        return true;
    }

    if (operation.command == "CLONE") {
        const std::string& copy_name = operation.argument;
        draft.files[copy_name] = draft.files.at(name);
        return true;
    }

    if (operation.command == "APPEND") {
        const std::string& source = operation.argument;
        if (!draft.exists(source)) {
            return false;
        }

        std::string data = draft.files.at(name).text();
        data += draft.files.at(source).text();
        draft.put(name, data, block_size, original);
        return true;
    }
    return false;
}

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
            Operation operation = read_operation(input);
            if (valid) {
                valid = execute(operation, draft, archive, block_size);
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
    for (const auto& [name, file] : archive.files) {
        std::string data = file.text();
        if (data.empty()) {
            data = "-";
        }
        output << name << ' ' << data << '\n';
    }
}
