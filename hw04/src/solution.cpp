#include <algorithm>
#include <exception>
#include <fstream>
#include <iostream>
#include <istream>
#include <iterator>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

struct Edit {
    bool left;
    int begin;
    int end;
    std::vector<std::string> replacement;
};

class Text {
public:
    std::vector<std::string> lines;

    Text part(int begin, int end) const {
        Text result;
        for (int i = begin; i < end; ++i) {
            result.lines.push_back(lines[i]);
        }
        return result;
    }

    void apply(const std::vector<Edit>& changes, int begin, bool left) {
        Text result;
        int position = 0;
        for (const Edit& change : changes) {
            if (change.left == left) {
                int from = change.begin - begin;
                int to = change.end - begin;
                result.append(part(position, from).lines);
                result.append(change.replacement);
                position = to;
            }
        }
        int end = static_cast<int>(lines.size());
        result.append(part(position, end).lines);
        lines = result.lines;
    }

    void append(const std::vector<std::string>& extra) {
        for (const std::string& line : extra) {
            lines.push_back(line);
        }
    }

    void write(std::ostream& output) const {
        for (const std::string& line : lines) {
            output << line << '\n';
        }
    }
};

bool same_edit(const Edit& a, const Edit& b) {
    return a.begin == b.begin && a.end == b.end && a.replacement == b.replacement;
}

bool by_position(const Edit& a, const Edit& b) {
    if (a.begin != b.begin) {
        return a.begin < b.begin;
    }
    if (a.end != b.end) {
        return a.end < b.end;
    }
    return a.left && !b.left;
}

Text read_text(std::istream& input, int count) {
    Text text;
    std::string line;
    std::getline(input, line);
    for (int i = 0; i < count; ++i) {
        std::getline(input, line);
        text.lines.push_back(line);
    }
    return text;
}

std::string edit_line(std::istream& input, const std::string& original) {
    int begin, end, from, to;
    input >> begin >> end >> from >> to;
    std::string result;
    for (int i = 0; i < begin; ++i) {
        result += original[i];
    }
    for (int i = from; i < to; ++i) {
        result += original[i];
    }
    for (int i = end; i < static_cast<int>(original.size()); ++i) {
        result += original[i];
    }
    return result;
}

void read_edits(std::istream& input, const Text& base, std::vector<Edit>& edits) {
    std::string side;
    int count;
    input >> side >> count;
    for (int i = 0; i < count; ++i) {
        Edit edit;
        std::string command;
        input >> command >> edit.begin;
        edit.left = (side == "LEFT");

        if (command == "SET") {
            int line_count;
            input >> edit.end >> line_count;
            Text text = read_text(input, line_count);
            edit.replacement = text.lines;
        }
        if (command == "COPY") {
            int from, to;
            input >> edit.end >> from >> to;
            Text copy = base.part(from, to);
            edit.replacement = copy.lines;
        }
        if (command == "EDIT") {
            edit.end = edit.begin + 1;
            std::string line = edit_line(input, base.lines[edit.begin]);
            edit.replacement.push_back(line);
        }
        edits.push_back(edit);
    }
}

void write_conflict(std::ostream& output, const Text& fragment,
                    const std::vector<Edit>& group, int begin) {
    Text left = fragment;
    Text right = fragment;
    left.apply(group, begin, true);
    right.apply(group, begin, false);

    output << "<<<<<<< LEFT\n";
    left.write(output);
    output << "=======\n";
    right.write(output);
    output << ">>>>>>> RIGHT\n";
}

void solve(std::istream& input, std::ostream& output) {
    int line_count;
    input >> line_count;
    Text base = read_text(input, line_count);
    std::vector<Edit> edits;
    read_edits(input, base, edits);
    read_edits(input, base, edits);
    std::sort(edits.begin(), edits.end(), by_position);

    int position = 0;
    int i = 0;
    int count = static_cast<int>(edits.size());
    while (i < count) {
        int begin = edits[i].begin;
        int end = edits[i].end;
        base.part(position, begin).write(output);

        std::vector<Edit> group;
        group.push_back(edits[i]);
        ++i;
        if (i < count && same_edit(group[0], edits[i])) {
            ++i;
        }

        while (i < count && edits[i].begin < end) {
            group.push_back(edits[i]);
            if (edits[i].end > end) {
                end = edits[i].end;
            }
            ++i;
        }

        if (group.size() == 1) {
            for (const std::string& line : group[0].replacement) {
                output << line << '\n';
            }
        } else {
            Text fragment = base.part(begin, end);
            write_conflict(output, fragment, group, begin);
        }
        position = end;
    }
    base.part(position, line_count).write(output);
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
