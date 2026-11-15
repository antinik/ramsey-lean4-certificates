#include <omp.h>
#include <iostream>
#include <random>
#include <cstdint>
#include <fstream>
#include <chrono>
#include <atomic>

constexpr int MAX_N = 32;
std::atomic<int> GLOBAL_RECORD_E{999999};

class TabuSolver {
public:
    int n, tid;
    uint32_t adj[3][MAX_N]{};
    int ec[MAX_N][MAX_N]{};
    int tabu[MAX_N][MAX_N][3]{};
    std::mt19937 rng;

    TabuSolver(int v, int t, uint32_t s) : n(v), tid(t), rng(s) { init(); }

    void init() {
        for (int c = 0; c < 3; ++c)
            for (int i = 0; i < n; ++i)
                adj[c][i] = 0;
        for (int i = 0; i < n; ++i) {
            for (int j = i + 1; j < n; ++j) {
                set_e(i, j, rng() % 3);
                for (int c = 0; c < 3; ++c)
                    tabu[i][j][c] = 0;
            }
        }
    }

    inline void set_e(int u, int v, int c) {
        for (int k = 0; k < 3; ++k) {
            adj[k][u] &= ~(1U << v);
            adj[k][v] &= ~(1U << u);
        }
        adj[c][u] |= (1U << v);
        adj[c][v] |= (1U << u);
        ec[u][v] = ec[v][u] = c;
    }

    inline int viol(int u, int v, int c) const {
        uint32_t cm = adj[c][u] & adj[c][v];
        if (c < 2) return __builtin_popcount(cm);
        int cnt = 0;
        while (cm) {
            int w = __builtin_ctz(cm);
            cm &= cm - 1;
            cnt += __builtin_popcount(adj[2][w] & cm);
        }
        return cnt;
    }

    int full_e() const {
        int k3 = 0, k4 = 0;
        for (int u = 0; u < n; ++u) {
            for (int v = u + 1; v < n; ++v) {
                int c = ec[u][v];
                if (c < 2) k3 += viol(u, v, c);
                else k4 += viol(u, v, 2);
            }
        }
        return (k3 / 3) + (k4 / 6);
    }

    void save(const std::string& fn) const {
        std::ofstream o(fn);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j)
                o << (i == j ? -1 : ec[i][j]) << (j + 1 == n ? "" : ",");
            o << "\n";
        }
    }

    void rep(int e, long long it) {
        int p = GLOBAL_RECORD_E.load();
        while (e < p && !GLOBAL_RECORD_E.compare_exchange_weak(p, e)) {}
        if (e < p) {
            #pragma omp critical
            {
                std::cout << "[Поток " << tid << " | Шаг " << it << "] МИНИМУМ: " << e << "\n" << std::flush;
                if (e == 0) {
                    save("witness_334.csv");
                    std::cout << "[OK] witness_334.csv сохранен!\n" << std::flush;
                }
            }
        }
    }

    void run(long long max_it) {
        int ce = full_e(), be = ce, stag = 0;
        rep(ce, 0);
        for (long long it = 1; it <= max_it; ++it) {
            if (GLOBAL_RECORD_E.load() == 0) return;
            if (stag > 10000) {
                init();
                ce = full_e();
                stag = 0;
            }
            int bu = -1, bv = -1, bc = -1, bd = 1e9, ties = 0;
            for (int u = 0; u < n; ++u) {
                for (int v = u + 1; v < n; ++v) {
                    int oc = ec[u][v];
                    int vb = viol(u, v, oc);
                    if (vb == 0) continue;
                    for (int c = 0; c < 3; ++c) {
                        if (c == oc) continue;
                        set_e(u, v, c);
                        int va = viol(u, v, c);
                        set_e(u, v, oc);
                        int d = va - vb;
                        if (it < tabu[u][v][c] && ce + d >= be) continue;
                        if (d < bd) {
                            bd = d; bu = u; bv = v; bc = c; ties = 1;
                        } else if (d == bd && (rng() % (++ties) == 0)) {
                            bu = u; bv = v; bc = c;
                        }
                    }
                }
            }
            if (bu == -1) {
                init();
                ce = full_e();
                stag = 0;
                continue;
            }
            int pc = ec[bu][bv];
            set_e(bu, bv, bc);
            ce += bd;
            tabu[bu][bv][pc] = static_cast<int>(it) + 6 + static_cast<int>(ce / 2) + (rng() % 7);
            if (ce < be) {
                be = ce;
                stag = 0;
                rep(ce, it);
            } else {
                stag++;
            }
        }
    }
};

int main(int argc, char** argv) {
    int n = (argc > 1) ? std::stoi(argv[1]) : 28;
    long long it = (argc > 2) ? std::stoll(argv[2]) : 500000;
    std::cout << "=== TabuCol поиск R(3,3,4) N=" << n << " ===\n";
    #pragma omp parallel
    {
        int t = omp_get_thread_num();
        uint32_t s = static_cast<uint32_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count()) + t * 104729;
        TabuSolver sol(n, t, s);
        sol.run(it);
    }
    std::cout << "=== Итоговый минимум: " << GLOBAL_RECORD_E.load() << " ===\n";
    return 0;
}
