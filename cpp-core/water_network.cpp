#include <algorithm>
#include <climits>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

struct Pipe {
    std::string id;
    int from, to, length, capacity, currentCapacity, repairHours, repairCost, benefit, criticality;
    bool failed = false;
};

struct Repair {
    std::string id;
    int hours, cost, benefit, criticality;
};

const std::vector<std::string> name = {
    "Reservoir", "Junction-1", "Junction-2", "Hospital", "Residential Zone", "Industrial Zone"
};
const std::vector<int> demand = {0, 0, 0, 30, 45, 40};
const std::vector<int> population = {0, 0, 0, 2500, 12000, 3000};
const int SOURCE = 0;

std::vector<Pipe> initialPipes() {
    return {
        {"P1", 0, 1, 3, 100, 100, 2, 8, 0, 0},
        {"P2", 0, 2, 4, 80, 80, 2, 7, 0, 0},
        {"P3", 1, 3, 2, 40, 40, 4, 12, 70, 9},
        {"P4", 1, 4, 3, 50, 50, 2, 6, 22, 3},
        {"P5", 2, 3, 3, 35, 35, 3, 10, 50, 7},
        {"P6", 2, 5, 4, 45, 45, 3, 9, 40, 5},
        {"P7", 2, 4, 2, 30, 30, 2, 6, 20, 3},
        {"P8", 1, 2, 2, 20, 20, 2, 5, 0, 0}
    };
}

void applyScenario(std::vector<Pipe>& pipes, const std::string& scenario) {
    auto findPipe = [&](const std::string& id) -> Pipe& {
        for (auto& pipe : pipes) if (pipe.id == id) return pipe;
        throw std::runtime_error("Unknown pipe");
    };
    if (scenario == "leak") {
        Pipe& pipe = findPipe("P4");
        pipe.currentCapacity = 20; // 60% capacity loss in the residential route.
    } else if (scenario == "hospital-cut") {
        Pipe& pipe = findPipe("P3");
        pipe.currentCapacity = 0;
        pipe.failed = true;
    } else if (scenario == "dual-failure") {
        for (const std::string id : {"P3", "P5"}) {
            Pipe& pipe = findPipe(id);
            pipe.currentCapacity = 0;
            pipe.failed = true;
        }
    }
}

std::vector<std::vector<int>> adjacency(const std::vector<Pipe>& pipes) {
    std::vector<std::vector<int>> graph(name.size());
    for (const auto& pipe : pipes) {
        if (pipe.currentCapacity <= 0) continue;
        graph[pipe.from].push_back(pipe.to);
        graph[pipe.to].push_back(pipe.from); // Physical connectivity is undirected.
    }
    return graph;
}

std::vector<bool> bfsReachable(const std::vector<Pipe>& pipes) {
    const auto graph = adjacency(pipes);
    std::vector<bool> seen(name.size(), false);
    std::queue<int> q;
    q.push(SOURCE); seen[SOURCE] = true;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (int v : graph[u]) if (!seen[v]) { seen[v] = true; q.push(v); }
    }
    return seen;
}

int connectedComponents(const std::vector<Pipe>& pipes) {
    const auto graph = adjacency(pipes);
    std::vector<bool> seen(name.size(), false);
    int components = 0;
    std::function<void(int)> dfs = [&](int u) {
        seen[u] = true;
        for (int v : graph[u]) if (!seen[v]) dfs(v);
    };
    for (int i = 0; i < static_cast<int>(name.size()); ++i) {
        if (!seen[i]) { ++components; dfs(i); }
    }
    return components;
}

std::pair<int, std::vector<int>> shortestPath(const std::vector<Pipe>& pipes, int target) {
    const int n = static_cast<int>(name.size());
    std::vector<std::vector<std::pair<int, int>>> graph(n);
    for (const auto& pipe : pipes) if (pipe.currentCapacity > 0) {
        graph[pipe.from].push_back({pipe.to, pipe.length});
        graph[pipe.to].push_back({pipe.from, pipe.length});
    }
    std::vector<int> dist(n, INT_MAX), parent(n, -1);
    std::priority_queue<std::pair<int,int>, std::vector<std::pair<int,int>>, std::greater<>> pq;
    dist[SOURCE] = 0; pq.push({0, SOURCE});
    while (!pq.empty()) {
        auto [d, u] = pq.top(); pq.pop();
        if (d != dist[u]) continue;
        for (auto [v, w] : graph[u]) if (d + w < dist[v]) {
            dist[v] = d + w; parent[v] = u; pq.push({dist[v], v});
        }
    }
    std::vector<int> path;
    if (dist[target] == INT_MAX) return {INT_MAX, path};
    for (int v = target; v != -1; v = parent[v]) path.push_back(v);
    std::reverse(path.begin(), path.end());
    return {dist[target], path};
}

struct FlowResult { int value; std::vector<bool> sourceSide; };
FlowResult maxFlowAndCut(const std::vector<Pipe>& pipes) {
    const int superSink = static_cast<int>(name.size());
    const int n = superSink + 1;
    std::vector<std::vector<int>> residual(n, std::vector<int>(n));
    for (const auto& pipe : pipes) residual[pipe.from][pipe.to] += pipe.currentCapacity;
    for (int i = 0; i < static_cast<int>(name.size()); ++i) if (demand[i] > 0) residual[i][superSink] = demand[i];
    int flow = 0;
    while (true) {
        std::vector<int> parent(n, -1);
        std::queue<int> q; q.push(SOURCE); parent[SOURCE] = SOURCE;
        while (!q.empty() && parent[superSink] == -1) {
            int u = q.front(); q.pop();
            for (int v = 0; v < n; ++v) if (parent[v] == -1 && residual[u][v] > 0) {
                parent[v] = u; q.push(v);
            }
        }
        if (parent[superSink] == -1) break;
        int add = INT_MAX;
        for (int v = superSink; v != SOURCE; v = parent[v]) add = std::min(add, residual[parent[v]][v]);
        for (int v = superSink; v != SOURCE; v = parent[v]) {
            residual[parent[v]][v] -= add;
            residual[v][parent[v]] += add;
        }
        flow += add;
    }
    std::vector<bool> sourceSide(n, false);
    std::queue<int> q; q.push(SOURCE); sourceSide[SOURCE] = true;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (int v = 0; v < n; ++v) if (!sourceSide[v] && residual[u][v] > 0) {
            sourceSide[v] = true; q.push(v);
        }
    }
    return {flow, sourceSide};
}

std::vector<Repair> damagedRepairs(const std::vector<Pipe>& pipes) {
    std::vector<Repair> repairs;
    for (const auto& pipe : pipes) if (pipe.currentCapacity < pipe.capacity && pipe.benefit > 0)
        repairs.push_back({pipe.id, pipe.repairHours, pipe.repairCost, pipe.benefit, pipe.criticality});
    return repairs;
}

std::vector<Repair> greedyRepairs(std::vector<Repair> repairs, int budget) {
    std::sort(repairs.begin(), repairs.end(), [](const Repair& a, const Repair& b) {
        return a.benefit * a.criticality * b.hours > b.benefit * b.criticality * a.hours;
    });
    std::vector<Repair> chosen;
    for (const auto& repair : repairs) if (repair.hours <= budget) {
        chosen.push_back(repair); budget -= repair.hours;
    }
    return chosen;
}

std::vector<Repair> dpRepairs(const std::vector<Repair>& repairs, int budget) {
    int n = static_cast<int>(repairs.size());
    std::vector<std::vector<int>> dp(n + 1, std::vector<int>(budget + 1));
    for (int i = 1; i <= n; ++i) for (int b = 0; b <= budget; ++b) {
        dp[i][b] = dp[i - 1][b];
        if (repairs[i - 1].hours <= b)
            dp[i][b] = std::max(dp[i][b], dp[i - 1][b - repairs[i - 1].hours] + repairs[i - 1].benefit);
    }
    std::vector<Repair> chosen;
    for (int i = n, b = budget; i > 0; --i) if (dp[i][b] != dp[i - 1][b]) {
        chosen.push_back(repairs[i - 1]); b -= repairs[i - 1].hours;
    }
    std::reverse(chosen.begin(), chosen.end());
    return chosen;
}

int sumBenefit(const std::vector<Repair>& repairs) { int total = 0; for (const auto& r : repairs) total += r.benefit; return total; }
int sumHours(const std::vector<Repair>& repairs) { int total = 0; for (const auto& r : repairs) total += r.hours; return total; }
int sumCost(const std::vector<Repair>& repairs) { int total = 0; for (const auto& r : repairs) total += r.cost; return total; }
std::string repairList(const std::vector<Repair>& repairs) { std::string text; for (const auto& r : repairs) text += (text.empty() ? "" : ", ") + r.id; return text.empty() ? "None" : text; }

int main(int argc, char* argv[]) {
    const std::string scenario = argc > 1 ? argv[1] : "dual-failure";
    if (scenario != "leak" && scenario != "hospital-cut" && scenario != "dual-failure") {
        std::cerr << "Usage: water_network [leak|hospital-cut|dual-failure]\n";
        return 1;
    }
    auto pipes = initialPipes();
    applyScenario(pipes, scenario);
    auto reachable = bfsReachable(pipes);
    auto [hospitalDistance, hospitalPath] = shortestPath(pipes, 3);
    auto flow = maxFlowAndCut(pipes);
    auto repairs = damagedRepairs(pipes);
    const int repairBudgetHours = 5;
    auto greedy = greedyRepairs(repairs, repairBudgetHours);
    auto dp = dpRepairs(repairs, repairBudgetHours);

    int affectedPeople = 0, totalDemand = 0, affectedDemand = 0;
    for (int i = 0; i < static_cast<int>(name.size()); ++i) if (demand[i] > 0) {
        totalDemand += demand[i];
        if (!reachable[i]) { affectedPeople += population[i]; affectedDemand += demand[i]; }
    }

    std::cout << "SMART WATER NETWORK -- PROTOTYPE REPORT\n";
    std::cout << "Scenario: " << scenario << "\n\n";
    std::cout << "Damaged pipes: ";
    bool damagedFirst = true;
    for (const auto& pipe : pipes) if (pipe.currentCapacity < pipe.capacity) {
        std::cout << (damagedFirst ? "" : ", ") << pipe.id;
        damagedFirst = false;
    }
    std::cout << (damagedFirst ? "None" : "") << "\n\n";
    std::cout << "1. BFS / DFS CONNECTIVITY\n";
    std::cout << "Connected components: " << connectedComponents(pipes) << "\n";
    std::cout << "Affected areas: ";
    bool first = true;
    for (int i = 0; i < static_cast<int>(name.size()); ++i) if (demand[i] > 0 && !reachable[i]) {
        std::cout << (first ? "" : ", ") << name[i]; first = false;
    }
    std::cout << (first ? "None" : "") << "\nAffected population: " << affectedPeople << "\n\n";
    std::cout << "2. DIJKSTRA ALTERNATIVE ROUTE\n";
    if (hospitalDistance == INT_MAX) std::cout << "Hospital route: unavailable\n\n";
    else {
        std::cout << "Hospital route distance: " << hospitalDistance << " km\nPath: ";
        for (size_t i = 0; i < hospitalPath.size(); ++i) std::cout << (i ? " -> " : "") << name[hospitalPath[i]];
        std::cout << "\n\n";
    }
    std::cout << "3. MAXIMUM FLOW / MINIMUM CUT\n";
    std::cout << "Total demand: " << totalDemand << " units/day\n";
    std::cout << "Maximum available flow: " << flow.value << " units/day\n";
    std::cout << "Estimated shortage: " << std::max(0, totalDemand - flow.value) << " units/day\n";
    std::cout << "Critical cut pipes: "; first = true;
    for (const auto& pipe : pipes) if (flow.sourceSide[pipe.from] && !flow.sourceSide[pipe.to] && pipe.currentCapacity > 0) {
        std::cout << (first ? "" : ", ") << pipe.id; first = false;
    }
    std::cout << (first ? "None" : "") << "\n\n";
    std::cout << "4. REPAIR OPTIMIZATION (" << repairBudgetHours << " repair hours)\n";
    std::cout << "Greedy repairs: " << repairList(greedy) << " | hours=" << sumHours(greedy) << " | cost=" << sumCost(greedy) << " | benefit=" << sumBenefit(greedy) << "\n";
    std::cout << "DP repairs: " << repairList(dp) << " | hours=" << sumHours(dp) << " | cost=" << sumCost(dp) << " | benefit=" << sumBenefit(dp) << "\n";
    std::cout << "\nNote: all capacities, demands, costs, and benefits are synthetic demonstration values.\n";
}
