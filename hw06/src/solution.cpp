#include <istream>
#include <map>
#include <ostream>
#include <string>
#include <vector>

struct Target {
    int duration;
    std::vector<std::string> dependencies;
    bool outdated = false;
    bool needed = false;
    int finish = -1;
};

void mark_needed(std::map<std::string, Target>& targets) {
    bool changed = true;
    while (changed) {
        changed = false;
        for (const auto& [name, target] : targets) {
            if (!target.needed) {
                continue;
            }
            for (const std::string& dependency : target.dependencies) {
                Target& required = targets.at(dependency);
                if (!required.needed) {
                    required.needed = true;
                    changed = true;
                }
            }
        }
    }
}

void mark_outdated(std::map<std::string, Target>& targets) {
    bool changed = true;
    while (changed) {
        changed = false;
        for (auto& [name, target] : targets) {
            if (target.outdated) {
                continue;
            }
            for (const std::string& dependency : target.dependencies) {
                if (targets.at(dependency).outdated) {
                    target.outdated = true;
                    changed = true;
                    break;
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

std::string first_ready_job(const std::map<std::string, Target>& targets, int time) {
    for (const auto& [name, target] : targets) {
        if (!in_plan(target)) {
            continue;
        }
        if (target.finish != -1) {
            continue;
        }
        if (ready(target, targets, time)) {
            return name;
        }
    }
    return "";
}

int next_finish(const std::vector<int>& free_at, int time) {
    int next = 0;
    for (int finish : free_at) {
        if (finish <= time) {
            continue;
        }
        if (next == 0 || finish < next) {
            next = finish;
        }
    }
    return next;
}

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

    mark_needed(targets);
    mark_outdated(targets);
    int remaining = count_matching(targets, in_plan);
    std::vector<Job> jobs;
    std::vector<int> free_at(worker_count + 1, 0);
    int time = 0;
    while (remaining > 0) {
        for (int worker = 1; worker <= worker_count; ++worker) {
            if (free_at[worker] > time) {
                continue;
            }

            std::string name = first_ready_job(targets, time);
            if (name.empty()) {
                break;
            }

            Target& target = targets.at(name);
            Job job;
            job.name = name;
            job.worker = worker;
            job.start = time;
            job.end = time + target.duration;
            jobs.push_back(job);

            target.finish = job.end;
            free_at[worker] = job.end;
            --remaining;
        }
        time = next_finish(free_at, time);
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
