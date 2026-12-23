// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#pragma once
#include <nlohmann/json.hpp>
#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace evo {
inline constexpr std::size_t season_limit=8*1024*1024, results_limit=1024*1024;
using Json = nlohmann::json;
using Id = std::string;
using Board = std::map<int, Json>;
using Grid = std::map<int, Id>;
struct Point {
    int clock;
    double x, y, z;
};
struct Race {
    Grid grid;                   // zero-based starting slot -> vehicle
    Grid candidate, binding;     // car number -> vehicle
    Board board, radar;
    Id player;
    Json session;
    uint64_t run{}, seq{}, full_time{}, rank_time{};
    int confirmed_boards{};
    bool ended{}, ambiguous{};
    std::map<Id, std::map<int, std::array<int,3>>> splits;
    std::map<Id, int> latest_lap;
    std::map<Id, std::map<int, Json>> laps;
    std::map<std::string, std::vector<std::string>> fields;
    void hud(std::string_view kind, const Json& data, uint64_t stamp);
    void gameplay(std::string_view line);
};
struct Memory {
    uint64_t stamp{};
    int status{}, lap{-1}, clock{-1};
    Id player;
    Json meta, physics;
    std::map<Id, Json> motion;
    std::map<Id, std::deque<Point>> history;
    void update(uint64_t t, const void* g, const void* p, const void* s);
};
struct Crossing {
    int step{-2}; // -2 grid, -1 opening line, then lap * 3 + split
    uint64_t ms{}, serial{};
    bool inferred{};
};
struct Native {
    std::map<Id,Json> entries, season, results;
    std::map<Id,std::string> driver_keys;
    std::map<std::string,double> strength, pending;
    std::map<Id,Crossing> logged, projected;
    std::map<Id,std::array<double,3>> previous;
    std::string phase, venue;
    uint64_t game_ms{}, green{}, end{}, previous_ms{}, serial{}, last_event{};
    int planned{};
    bool conflict{};
    void parse(Race& race, std::string_view channel, std::string_view line, uint64_t ms);
    bool roster(const Race& race, Id& player) const;
    bool matches(const Race& race, const Memory& m) const;
    void observe(const Race& race, const Memory& m);
    void enrich(Json& out,const Race& race,const Memory& m) const;
    bool attach_season(const Race& race, std::string_view bytes);
    bool attach_results(const Race& race, std::string_view bytes);
};
uint64_t log_ms(std::string_view timestamp);
class Session {
    std::string partial, message, key;
    bool skipping{};
    unsigned part{}, errors{}, skipped{};
    void line(std::string_view line);
public:
    Race race;
    Memory memory;
    Native native;
    void update(uint64_t t,const void* g,const void* p,const void* s);
    void feed(std::string_view bytes);
    Json snapshot(bool live) const;
};
}
