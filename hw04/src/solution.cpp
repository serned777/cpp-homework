#include <algorithm>
#include <istream>
#include <ostream>
#include <string>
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

    void apply(const std::vector<Edit>& changes, int first_line, bool left_side) {
        std::vector<std::string> result;
        int position = 0;

        for (const Edit& edit : changes) {
            if (edit.left != left_side) {
                continue;
            }

            int start = edit.begin - first_line;
            while (position < start) {
                result.push_back(lines[position]);
                ++position;
            }

            for (const std::string& line : edit.replacement) {
                result.push_back(line);
            }
            position = edit.end - first_line;
        }

        while (position < static_cast<int>(lines.size())) {
            result.push_back(lines[position]);
            ++position;
        }
        lines = result;
    }

    void write(std::ostream& output) const {
        for (const std::string& line : lines) {
            output << line << '\n';
        }
    }
};

bool same_edit(const Edit& a, const Edit& b) {
    if (a.begin != b.begin || a.end != b.end) {
        return false;
    }
    return a.replacement == b.replacement;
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
        } else if (command == "COPY") {
            int from, to;
            input >> edit.end >> from >> to;
            Text copy = base.part(from, to);
            edit.replacement = copy.lines;
        } else if (command == "EDIT") {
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
    int next_edit = 0;
    int count = static_cast<int>(edits.size());
    while (next_edit < count) {
        int begin = edits[next_edit].begin;
        int end = edits[next_edit].end;
        for (int line = position; line < begin; ++line) {
            output << base.lines[line] << '\n';
        }

        std::vector<Edit> group;
        group.push_back(edits[next_edit]);
        ++next_edit;
        if (next_edit < count && same_edit(group[0], edits[next_edit])) {
            ++next_edit;
        }

        while (next_edit < count && edits[next_edit].begin < end) {
            group.push_back(edits[next_edit]);
            if (edits[next_edit].end > end) {
                end = edits[next_edit].end;
            }
            ++next_edit;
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
    for (int line = position; line < line_count; ++line) {
        output << base.lines[line] << '\n';
    }
}
