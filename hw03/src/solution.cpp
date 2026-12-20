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

struct Event {
    int key;
    int id;
    std::string command;
    std::string team;
    int problem = 0;
    int minute = 0;
    std::string verdict;
};

struct TeamResult {
    std::string name;
    int solved = 0;
    int penalty = 0;
};

bool earlier_event(const Event& a, const Event& b) {
    return a.key < b.key;
}

bool earlier_attempt(const Event& a, const Event& b) {
    if (a.minute != b.minute) {
        return a.minute < b.minute;
    }
    return a.id < b.id;
}

bool higher_in_table(const TeamResult& a, const TeamResult& b) {
    if (a.solved != b.solved) {
        return a.solved > b.solved;
    }
    if (a.penalty != b.penalty) {
        return a.penalty < b.penalty;
    }
    return a.name < b.name;
}

void record_event(std::vector<Event>& attempts, const Event& event) {
    if (event.command == "SUB") {
        attempts.push_back(event);
        return;
    }
    for (Event& attempt : attempts) {
        if (attempt.id == event.id) {
            attempt.verdict = event.verdict;
            return;
        }
    }
}

void score_problem(TeamResult& team, int problem, const std::vector<Event>& attempts) {
    int wrong = 0;
    for (const Event& attempt : attempts) {
        if (attempt.team != team.name || attempt.problem != problem) {
            continue;
        }
        if (attempt.verdict == "WA") {
            ++wrong;
        }
        if (attempt.verdict == "OK") {
            ++team.solved;
            team.penalty += attempt.minute + 20 * wrong;
            return;
        }
    }
}

void print_table(std::ostream& output, std::vector<TeamResult> results,
                 std::vector<Event> attempts, int problem_count) {
    std::sort(attempts.begin(), attempts.end(), earlier_attempt);
    for (TeamResult& team : results) {
        for (int problem = 1; problem <= problem_count; ++problem) {
            score_problem(team, problem, attempts);
        }
    }

    std::sort(results.begin(), results.end(), higher_in_table);
    int place = 1;
    for (std::size_t i = 0; i < results.size(); ++i) {
        const TeamResult& team = results[i];
        if (i > 0) {
            const TeamResult& previous = results[i - 1];
            if (team.solved != previous.solved || team.penalty != previous.penalty) {
                place = static_cast<int>(i) + 1;
            }
        }
        output << place << ' ' << team.name << ' ' << team.solved << ' ' << team.penalty << '\n';
    }
}

void solve(std::istream& input, std::ostream& output) {
    int team_count, problem_count, event_count, freeze;
    input >> team_count >> problem_count >> event_count >> freeze;
    std::vector<TeamResult> teams(team_count);
    for (int i = 0; i < team_count; ++i) {
        input >> teams[i].name;
    }

    std::vector<Event> journal(event_count);
    for (Event& event : journal) {
        input >> event.command >> event.key >> event.id;
        if (event.command == "SUB") {
            input >> event.team >> event.problem >> event.minute;
        }
        input >> event.verdict;
    }
    std::sort(journal.begin(), journal.end(), earlier_event);

    std::vector<Event> attempts;
    int i = 0;
    while (i < event_count && journal[i].key <= freeze) {
        record_event(attempts, journal[i]);
        ++i;
    }
    output << "FROZEN\n";
    print_table(output, teams, attempts, problem_count);

    while (i < event_count) {
        record_event(attempts, journal[i]);
        ++i;
    }
    output << "FINAL\n";
    print_table(output, teams, attempts, problem_count);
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
