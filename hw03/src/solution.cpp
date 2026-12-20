#include <algorithm>
#include <istream>
#include <ostream>
#include <string>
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
        if (attempt.team != team.name) {
            continue;
        }
        if (attempt.problem != problem || attempt.verdict == "VOID") {
            continue;
        }
        if (attempt.verdict == "WA") {
            ++wrong;
        }
        if (attempt.verdict == "OK") {
            ++team.solved;
            int problem_penalty = attempt.minute + 20 * wrong;
            team.penalty += problem_penalty;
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
    int number = 0;
    int previous_solved = -1;
    int previous_penalty = -1;

    for (const TeamResult& team : results) {
        ++number;
        if (team.solved != previous_solved || team.penalty != previous_penalty) {
            place = number;
        }
        previous_solved = team.solved;
        previous_penalty = team.penalty;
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

    std::vector<Event> frozen_attempts;
    std::vector<Event> all_attempts;
    for (const Event& event : journal) {
        if (event.key <= freeze) {
            record_event(frozen_attempts, event);
        }
        record_event(all_attempts, event);
    }

    output << "FROZEN\n";
    print_table(output, teams, frozen_attempts, problem_count);

    output << "FINAL\n";
    print_table(output, teams, all_attempts, problem_count);
}
