#include <istream>
#include <ostream>
#include <string>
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
    int consecutive = 0;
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
            ++consecutive;
        } else {
            consecutive = 0;
        }
        if (consecutive == size) {
            return seat - size + 1;
        }
    }
    return 0;
}

Ticket find_ticket(const std::vector<std::string>& seats, const Request& group) {
    Ticket ticket;
    ticket.first = find_block(seats, group.from, group.to, group.size);
    if (ticket.first != 0) {
        return ticket;
    }

    for (int station = group.to - 1; station > group.from; --station) {
        int before = find_block(seats, group.from, station, group.size);
        if (before == 0) {
            continue;
        }

        int after = find_block(seats, station, group.to, group.size);
        if (after != 0) {
            ticket.first = before;
            ticket.change = station;
            ticket.second = after;
            return ticket;
        }
    }
    return ticket;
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

void cancel_request(std::vector<std::string>& seats, std::vector<Request>& groups, int id) {
    for (Request& group : groups) {
        if (group.id != id) {
            continue;
        }
        group.cancelled = true;
        if (group.ticket.first == 0) {
            return;
        }
        mark_seats(seats, group, '.');
        break;
    }

    for (Request& group : groups) {
        if (!group.cancelled && group.ticket.first == 0) {
            try_to_seat(seats, group);
        }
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
            cancel_request(seats, groups, id);
            --active;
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
