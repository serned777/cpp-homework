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

struct Ticket {
    int first = 0;
    int change = 0;
    int second = 0;
};

struct Request {
    int id;
    int from;
    int to;
    int size;
    Ticket ticket;
    bool cancelled = false;
};

int find_block(const std::vector<std::string>& seats, int from, int to, int size) {
    int count = 0;
    int places = static_cast<int>(seats[from].size()) - 1;
    for (int seat = 1; seat <= places; ++seat) {
        bool free = true;
        for (int station = from; station < to; ++station) {
            if (seats[station][seat] == 'X') {
                free = false;
                break;
            }
        }

        if (free) {
            ++count;
        } else {
            count = 0;
        }
        if (count == size) {
            return seat - size + 1;
        }
    }
    return 0;
}

Ticket find_ticket(const std::vector<std::string>& seats, const Request& group) {
    int first = find_block(seats, group.from, group.to, group.size);
    if (first != 0) {
        return {first, 0, 0};
    }

    for (int change = group.to - 1; change > group.from; --change) {
        first = find_block(seats, group.from, change, group.size);
        int second = find_block(seats, change, group.to, group.size);
        if (first != 0 && second != 0) {
            return {first, change, second};
        }
    }
    return {};
}

void mark_seats(std::vector<std::string>& seats, const Request& group, char value) {
    const Ticket& ticket = group.ticket;
    for (int station = group.from; station < group.to; ++station) {
        int first = ticket.first;
        if (ticket.change != 0 && station >= ticket.change) {
            first = ticket.second;
        }
        for (int seat = first; seat < first + group.size; ++seat) {
            seats[station][seat] = value;
        }
    }
}

void try_to_seat(std::vector<std::string>& seats, Request& group) {
    group.ticket = find_ticket(seats, group);
    if (group.ticket.first != 0) {
        mark_seats(seats, group, 'X');
    }
}

void solve(std::istream& input, std::ostream& output) {
    int station_count, seat_count, operation_count;
    input >> station_count >> seat_count >> operation_count;
    std::string empty_row(seat_count + 1, '.');
    std::vector<std::string> seats(station_count, empty_row);
    std::vector<Request> groups;
    int active = 0;

    for (int i = 0; i < operation_count; ++i) {
        std::string command;
        int id;
        input >> command >> id;
        if (command == "BOOK") {
            Request group{};
            group.id = id;
            input >> group.from >> group.to >> group.size;
            try_to_seat(seats, group);
            groups.push_back(group);
            ++active;
        } else {
            bool seats_freed = false;
            for (Request& group : groups) {
                if (group.id == id) {
                    group.cancelled = true;
                    --active;
                    if (group.ticket.first != 0) {
                        mark_seats(seats, group, '.');
                        seats_freed = true;
                    }
                    break;
                }
            }

            if (seats_freed) {
                for (Request& waiting : groups) {
                    if (!waiting.cancelled && waiting.ticket.first == 0) {
                        try_to_seat(seats, waiting);
                    }
                }
            }
        }
    }

    output << "ACTIVE " << active << '\n';
    for (const Request& group : groups) {
        if (group.cancelled) {
            continue;
        }
        const Ticket& ticket = group.ticket;
        if (ticket.first == 0) {
            output << "WAIT " << group.id << '\n';
        } else if (ticket.change == 0) {
            output << "SEATED " << group.id << ' ' << ticket.first << '\n';
        } else {
            output << "MOVE " << group.id << ' ' << ticket.change << ' '
                   << ticket.first << ' ' << ticket.second << '\n';
        }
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
