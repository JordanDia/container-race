#include <print>
#include <chrono>
#include <random>
#include <vector>
#include <deque>
#include <list>
#include <set>
#include <unordered_set>
#include <unordered_map>
#include <map>
#include <numeric>
#include <algorithm>
#include <limits>
#include <cstdint>
#include <string_view>

using Clock = std::chrono::steady_clock;
using std::chrono::duration_cast;
using std::chrono::nanoseconds;

template <typename F>
double Median_ns(F&& f, int runs = 7)
{
    // warm up
    f();

    std::vector<double> times;
    times.reserve(runs);
    for (int i = 0; i < runs; i++)
    {
        auto start = Clock::now();
        f();
        auto end = Clock::now();
        times.push_back(duration_cast<nanoseconds>(end - start).count());
    }

    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

auto GetMemoryGaps(const std::list<int>& l)
{
    std::map<std::intptr_t, int> gaps;
    const int* prev = nullptr;
    for (auto it = l.begin(); it != l.end(); it++)
    {
        const int* curr = &*it;
        if (prev != nullptr)
        {
            auto gap = reinterpret_cast<std::intptr_t>(curr) - reinterpret_cast<std::intptr_t>(prev);
            gaps[gap]++;
        }
        prev = curr;
    }

    std::vector<std::pair<std::intptr_t, int>> gapsVec(gaps.begin(), gaps.end());

    std::sort(gapsVec.begin(), gapsVec.end(), [](const auto& a, const auto& b) {
        return a.second > b.second;
    });

    return gapsVec;
}

void RunE1(std::mt19937& gen, long long& sink)
{
    int N[5] = { 1'000, 10'000, 100'000, 1'000'000, 10'000'000 };
    
    for (int n : N)
    {
        std::vector<int> v(n);

        std::iota(v.begin(), v.end(), 0);

        auto v_copy = v;
        std::shuffle(v_copy.begin(), v_copy.end(), gen);

        std::deque<int> d(v.begin(), v.end());
        std::list<int> l(v.begin(), v.end());
        std::set<int> s(v.begin(), v.end());
        std::unordered_set<int> u(v.begin(), v.end());

        std::list<int> l_scattered(v_copy.begin(), v_copy.end());
        l_scattered.sort();

        // check if l is laid out in order
        auto listGaps = GetMemoryGaps(l);
        auto listScatteredGaps = GetMemoryGaps(l_scattered);


        std::println(stderr, "N = {}, gaps below", n);
        for (int i = 0; i < std::min(5, (int)listGaps.size()); i++)
            std::println(stderr, "list: gap = {}, count = {}", listGaps[i].first, listGaps[i].second);

        for (int i = 0; i < std::min(5, (int)listScatteredGaps.size()); i++)
            std::println(stderr, "list scattered: gap = {}, count = {}", listScatteredGaps[i].first, listScatteredGaps[i].second);

        int reps = 10'000'000 / n;
        auto sumVector = [&] {
            long long sum = 0;
            for (int i = 0; i < reps; i++)
            {
                for (int x : v)
                    sum += x;
                sink += sum;
            }
        };
        auto sumDeque = [&] {
            long long sum = 0;

            for (int i = 0; i < reps; i++)
            {
                for (int x : d)
                    sum += x;
                sink += sum;
            }
        };
        auto sumList = [&] {
            
            long long sum = 0;
            for (int i = 0; i < reps; i++)
            {
                for (int x : l)
                sum += x;
                sink += sum;
            }
        };
        auto sumListScattered = [&] {

            long long sum = 0;
            for (int i = 0; i < reps; i++)
            {
                for (int x : l_scattered)
                    sum += x;
                sink += sum;
            }
        };
        auto sumSet = [&] {
            long long sum = 0;
            for (int i = 0; i < reps; i++)
            {
                for (int x : s)
                    sum += x;
                sink += sum;
            }
        };
        auto sumUnorderedSet = [&] {
            long long sum = 0;
            for (int i = 0; i < reps; i++)
            {
                for (int x : u)
                    sum += x;
                sink += sum;
            }
        };

        double vTime = Median_ns(sumVector);
        double dTime = Median_ns(sumDeque);
        double lTime = Median_ns(sumList);
        double l_scatteredTime = Median_ns(sumListScattered);
        double sTime = Median_ns(sumSet);
        double uTime = Median_ns(sumUnorderedSet);

        std::println("E1,vector,{},{:.3f}", n, vTime / (n * reps));
        std::println("E1,deque,{},{:.3f}", n, dTime / (n * reps));
        std::println("E1,list,{},{:.3f}", n, lTime / (n * reps));
        std::println("E1b,list_fragmented,{},{:.3f}", n, l_scatteredTime / (n * reps));
        std::println("E1,set,{},{:.3f}", n, sTime / (n * reps));
        std::println("E1,unordered_set,{},{:.3f}", n, uTime / (n * reps));

        std::println(stderr, "done N={}", n);
    }
}

void RunE2(std::mt19937& gen, long long& sink)
{
    constexpr std::size_t N = 1'000'000;

    std::map<int, int> m;
    std::unordered_map<int, int> um;
    std::unordered_map<int, int> reservedUm;
    reservedUm.reserve(N);

    std::uniform_int_distribution randomValue(1, std::numeric_limits<int>::max());

    std::unordered_set<int> seen;
    seen.reserve(N);

    std::vector<int> keys;
    keys.reserve(N);

    while (keys.size() < N)
    {
        int num = randomValue(gen);
        auto insertSuccess = seen.insert(num).second;
        if (insertSuccess)
            keys.push_back(num);
    }

    for (int i : keys)
        um[i] = i;

    for (int i : keys)
        reservedUm[i] = i;

    for (int i : keys)
        m[i] = i;

    std::vector<int> v(keys.begin(), keys.end());
    std::sort(v.begin(), v.end());

    std::vector<int> queries;
    queries.reserve(N);
    std::uniform_int_distribution<std::size_t> index(0, keys.size() - 1);
    for (auto i = 0uz; i < N; i++)
        queries.push_back(keys[index(gen)]);
    
    

    auto vLookup = [&] {
        long long sum = 0;
        int misses = 0;
        for (auto i = 0uz; i < N; i++)
        {
            auto it = std::lower_bound(v.begin(), v.end(), queries[i]);
            if (it != v.end() && *it == queries[i])
                sum += *it;
            else
                misses++;
        }
        if (misses != 0)
            std::println(stderr, "vector: {} misses!", misses);
        sink += sum;
    };

    auto umLookup = [&] {
        long long sum = 0;
        int misses = 0;
        for (auto i = 0uz; i < N; i++)
        {
            auto it = um.find(queries[i]);
            if (it != um.end())
                sum += it->second;
            else
                misses++;
        }
        if (misses != 0)
            std::println(stderr, "unordered_map: {} misses!", misses);
        sink += sum;
    };

    auto reservedUmLookup = [&] {
        long long sum = 0;
        int misses = 0;
        for (auto i = 0uz; i < N; i++)
        {
            auto it = reservedUm.find(queries[i]);
            if (it != reservedUm.end())
                sum += it->second;
            else
                misses++;
        }
        if (misses != 0)
            std::println(stderr, "reserved unordered_map: {} misses!", misses);
        sink += sum;
    };

    auto mLookup = [&] {
        long long sum = 0;
        int misses = 0;
        for (auto i = 0uz; i < N; i++)
        {
            auto it = m.find(queries[i]);
            if (it != m.end())
                sum += it->second;
            else
                misses++;
        }
        if (misses != 0)
            std::println(stderr, "map: {} misses!", misses);
        sink += sum;
    };

    double vTime = Median_ns(vLookup);
    double umTime = Median_ns(umLookup);
    double reservedUmTime = Median_ns(reservedUmLookup);
    double mTime = Median_ns(mLookup);

    std::println("E2,vector,{},{:.3f}", N, vTime / 1'000'000);
    std::println("E2,unordered_map,{},{:.3f}", N, umTime  / 1'000'000);
    std::println("E2,unordered_map_reserved,{},{:.3f}", N, reservedUmTime / 1'000'000);
    std::println("E2,map,{},{:.3f}", N, mTime / 1'000'000);
}

void RunE3(std::mt19937& gen, long long& sink)
{
    constexpr std::size_t N = 1'000'000;

    auto buildV = [&] {
        std::vector<int> v;
        for (auto i = 0uz; i < N; i++)
            v.push_back(i);
        sink += v.size();
    };

    auto buildReservedV = [&] {
        std::vector<int> reservedV;
        reservedV.reserve(N);
        for (auto i = 0uz; i < N; i++)
            reservedV.push_back(i);
        sink += reservedV.size();
    };

    auto buildL = [&] {
        std::list<int> l;
        for (auto i = 0uz; i < N; i++)
            l.push_back(i);
        sink += l.size();
    };

    std::vector<int> indices;
    indices.reserve(N);
    for (auto i = 0uz; i < N; i++)
    {
        indices.push_back(i);
    }
    std::shuffle(indices.begin(), indices.end(), gen);

    auto buildM = [&] {
        std::map<int, int> m;
        for (auto i = 0uz; i < N; i++)
            m[indices[i]] = i;
        sink += m.size();
    };

    auto vTime = Median_ns(buildV);
    auto reservedVTime = Median_ns(buildReservedV);
    auto lTime = Median_ns(buildL);
    auto mTime = Median_ns(buildM);

    std::println("E3,vector,{},{:.3f}", N, vTime / 1'000'000);
    std::println("E3,vector_reserved,{},{:.3f}", N, reservedVTime / 1'000'000);
    std::println("E3,list,{},{:.3f}", N, lTime / 1'000'000);
    std::println("E3,map,{},{:.3f}", N, mTime / 1'000'000);
}

void RunE4(std::mt19937& gen, long long& sink)
{
    std::size_t N[3] = { 1'000, 5'000, 20'000 };

    for (auto n : N)
    {
        std::vector<size_t> pos(n);
        for (auto i = 0uz; i < n; i++)
            pos[i] = std::uniform_int_distribution<std::size_t>(0, i)(gen);

        auto buildV = [&] {
            std::vector<int> v;
            for (auto i = 0uz; i < n; i++) 
                v.insert(std::next(v.begin(), pos[i]), i);
            sink += v.size();
        };

        auto buildL = [&] {
            std::list<int> l;
            for (auto i = 0uz; i < n; i++)
                l.insert(std::next(l.begin(), pos[i]), i);
            sink += l.size();
        };

        auto vTime = Median_ns(buildV);
        auto lTime = Median_ns(buildL);

        std::println("E4,vector,{},{:.3f}", n, vTime / 1'000'000);
        std::println("E4,list,{},{:.3f}", n, lTime / 1'000'000);

        std::println(stderr, "Done N = {}", n);
    }
}

int main(int argc, char* argv[])
{
    std::println("experiment,container,N,ns_per_op");

    int seed = 42;
    std::mt19937 gen(seed);

    long long sink = 0;

    if (argc >= 2)
    {
        std::string_view arg = argv[1];
        if (arg == "e1")
            RunE1(gen, sink);
        else if (arg == "e2")
            RunE2(gen, sink);
        else if (arg == "e3")
            RunE3(gen, sink);
        else if (arg == "e4")
            RunE4(gen, sink);
    }
    else
    {
        RunE1(gen, sink);
        RunE2(gen, sink);
        RunE3(gen, sink);
        RunE4(gen, sink);
    }

    std::println(stderr, "sink = {}", sink);
}
