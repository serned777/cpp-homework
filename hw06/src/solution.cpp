#include <exception>
#include <fstream>
#include <iostream>
#include <istream>
#include <iterator>
#include <map>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

struct Target {
    int duration;
    std::vector<std::string> dependencies;
    bool outdated = false;
    bool needed = false;
    int finish = -1;
};

void mark_targets(std::map<std::string, Target>& targets) {
    bool changed = true;
    while (changed) {
        changed = false;
        for (auto& entry : targets) {
            Target& target = entry.second;
            for (const std::string& name : target.dependencies) {
                Target& dependency = targets.at(name);
                if (target.needed && !dependency.needed) {
                    dependency.needed = true;
                    changed = true;
                }
                if (dependency.outdated && !target.outdated) {
                    target.outdated = true;
                    changed = true;
                }
            }
        }
    }
}

bool in_plan(const Target& target) {
    return target.needed && target.outdated && target.duration > 0;
}

template<class Predicate>
int count_matching(const std::map<std::string, Target>& targets, Predicate matches) {
    int count = 0;
    for (const auto& entry : targets) {
        if (matches(entry.second)) {
            ++count;
        }
    }
    return count;
}

bool ready(const Target& target, const std::map<std::string, Target>& targets, int time) {
    for (const std::string& name : target.dependencies) {
        const Target& dependency = targets.at(name);
        if (!in_plan(dependency)) {
            continue;
        }
        if (dependency.finish == -1 || dependency.finish > time) {
            return false;
        }
    }
    return true;
}

struct Job {
    int start;
    int end;
    int worker;
    std::string name;
};

void solve(std::istream& input, std::ostream& output) {
    int target_count, worker_count, change_count, request_count;
    input >> target_count >> worker_count >> change_count >> request_count;

    std::map<std::string, Target> targets;
    for (int i = 0; i < target_count; ++i) {
        std::string name;
        int dependency_count;
        Target target{};
        input >> name >> target.duration >> dependency_count;
        for (int j = 0; j < dependency_count; ++j) {
            std::string dependency;
            input >> dependency;
            target.dependencies.push_back(dependency);
        }
        targets[name] = target;
    }
    for (int i = 0; i < change_count; ++i) {
        std::string name;
        input >> name;
        targets.at(name).outdated = true;
    }
    for (int i = 0; i < request_count; ++i) {
        std::string name;
        input >> name;
        targets.at(name).needed = true;
    }

    mark_targets(targets);
    int remaining = count_matching(targets, in_plan);
    std::vector<Job> jobs;
    std::vector<int> free_at(worker_count + 1, 0);
    for (int time = 0; remaining > 0; ++time) {
        bool new_work_possible = false;
        std::vector<int> free_workers;
        for (int i = 1; i <= worker_count; ++i) {
            if (free_at[i] == time) {
                new_work_possible = true;
            }
            if (free_at[i] <= time) {
                free_workers.push_back(i);
            }
        }
        if (!new_work_possible) {
            continue;
        }

        std::size_t next = 0;
        for (auto& entry : targets) {
            if (next == free_workers.size()) {
                break;
            }
            Target& target = entry.second;
            if (!in_plan(target) || target.finish != -1) {
                continue;
            }
            if (!ready(target, targets, time)) {
                continue;
            }

            int worker = free_workers[next];
            ++next;
            target.finish = time + target.duration;
            free_at[worker] = target.finish;
            jobs.push_back({time, target.finish, worker, entry.first});
            --remaining;
        }
    }

    int last_finish = 0;
    for (int finish : free_at) {
        if (finish > last_finish) {
            last_finish = finish;
        }
    }
    output << "PLAN " << jobs.size() << ' ' << last_finish << '\n';
    for (const Job& job : jobs) {
        output << job.start << ' ' << job.end << ' ' << job.worker << ' ' << job.name << '\n';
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
