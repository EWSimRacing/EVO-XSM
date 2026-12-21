// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#include "session.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <regex>

namespace evo {
using View=std::string_view;
namespace {
std::string uid(std::string s) {
    std::erase(s,'-');
    if (s.size()!=32 || s.find_first_not_of("0123456789abcdef")!=s.npos)
        throw std::invalid_argument("vehicle");
    return s;
}
std::string lap_text(int ms) {
    char buf[32];
    std::snprintf(buf,sizeof buf,"%02d:%02d.%03d",ms/60000,(ms/1000)%60,ms%1000);
    return buf;
}
struct Gate {double x,y,z,dx,dz;};
// World-space measurements from the 0.10.2 Brands Hatch 12:07 and Monza recordings.
// Sequence is S1, S2, finish. Normals point in the direction of travel.
constexpr Gate brands[]={{-96.644,136.78,-323.898,-.9447,.328},
    {367.549,161.01,335.500,-.3804,.9248},{-137.293,144.37,-390.949,.9142,-.4052}};
constexpr Gate monza[]={{236.099,49.33,-977.253,.9982,-.0599},
    {114.527,42.98,-262.086,-.7482,.6635},{-392.012,39.46,565.635,.0762,-.9971}};
const Gate* gates(const Memory& m) {
    if (!m.meta.is_object() || m.meta.value("layout","")!="GP") return nullptr;
    auto track=m.meta.value("track","");
    return track=="Brands Hatch"?brands:track=="Monza"?monza:nullptr;
}
}

uint64_t log_ms(View stamp) {
    if (stamp.size()!=23) return 0;
    int y,mo,d,h,mi,sec,ms;
    if (sscanf_s(std::string(stamp).c_str(),"%4d-%2d-%2d %2d:%2d:%2d.%3d",
        &y,&mo,&d,&h,&mi,&sec,&ms)!=7 || y<1970 || y>3000 || ms<0) return 0;
    std::tm tm{};
    tm.tm_year=y-1900; tm.tm_mon=mo-1; tm.tm_mday=d;
    tm.tm_hour=h; tm.tm_min=mi; tm.tm_sec=sec; tm.tm_isdst=-1;
    auto t=std::mktime(&tm);
    return t<0?0:uint64_t(t)*1000+ms;
}

void Native::parse(Race& race, View channel, View text, uint64_t ms) {
    if (!ms || text.empty() || text.size()>4096) return;
    if (text.back()=='\r') text.remove_suffix(1);
    std::cmatch v;
    auto match=[&](const std::regex& re){return std::regex_search(text.data(),text.data()+text.size(),v,re);};
    if (channel.starts_with("[server]")) {
        if (!game_ms || end) return;
        if (text.starts_with("Connecting Car ")) {
            static const std::regex re(R"re(^Connecting Car ([0-9a-f-]+) \(([^|]+) \| .*?\(AI: (true|false)\))re");
            if (!match(re)) return;
            auto& c=entries[uid(v[1])];
            auto name=v[2].str();
            bool ai=v[3].str()=="true";
            if (c.contains("driver_name") && (c["driver_name"]!=name || c["ai"]!=ai)) conflict=true;
            c["driver_name"]=name;
            c["ai"]=ai;
            auto space=name.find(' ');
            c["first_name"]=name.substr(0,space);
            c["last_name"]=space==name.npos?"":name.substr(space+1);
            if (ai && strength.contains(name) && strength.at(name)>=0) c["strength"]=strength.at(name);
        } else if (text.starts_with("assigning pit slot ")) {
            static const std::regex re(R"(^assigning pit slot (\d+) competitor_id .*?([a-f0-9]{16}-[a-f0-9]{16}) car_number (\d+))");
            if (!match(re)) return;
            auto& c=entries[uid(v[2])];
            int n=std::stoi(v[3]);
            if (c.contains("car_number") && c["car_number"]!=n) conflict=true;
            c["car_number"]=n;
            c["pit_slot"]=std::stoi(v[1]);
        }
        return;
    }
    if (text.starts_with("Opponent: ")) {
        static const std::regex re(R"(^Opponent: (.+) \| Strength: ([0-9.]+))");
        if (match(re)) {
            auto name=v[1].str();
            pending[name]=pending.contains(name)?-1:std::stod(v[2]);
        }
        return;
    }
    if (text.starts_with("Game Started! ")) {
        auto selected=std::move(pending);
        *this=Native{};
        race=Race{};
        constexpr View start="Game Started! GameModeType_INSTANT_RACE | ";
        if (text.starts_with(start)) {
            game_ms=ms;
            strength=std::move(selected);
            auto tail=text.substr(start.size());
            venue=std::string(tail.substr(0,tail.find(" Race ")));
            static const std::regex re(R"(\s(\d+) laps? @)");
            if (match(re)) planned=std::stoi(v[1]);
        }
        return;
    }
    if (!game_ms) return;
    if (text.starts_with("RACE GRID: ") && text.find("Position: 0")!=text.npos && (green || end)) {
        green=end=last_event=previous_ms=serial=0;
        phase.clear(); logged.clear(); projected.clear(); previous.clear(); results.clear();
    }
    constexpr View change="changing session phase ";
    if (text.starts_with(change)) {
        auto arrow=text.find(" -> ");
        if (arrow==text.npos) return;
        phase=std::string(text.substr(arrow+4));
        if (phase=="Session" && !green) green=ms;
        if (phase=="Ended") end=ms;
        last_event=ms;
        return;
    }
    if (end) return;
    if (text.starts_with("Split completed for car ") && green) {
        static const std::regex re(R"(^Split completed for car ([0-9a-f-]+): \(\d+ ms, splitindex ([012])\) lap:(\d+))");
        if (!match(re)) return;
        auto id=uid(v[1]);
        int lap=std::stoi(v[3]);
        if (lap>=100000) return;
        int step=lap*3+std::stoi(v[2]);
        if (!logged.contains(id) && step==2) step=-1;
        auto& last=logged[id];
        if (step<=last.step) return;
        last={step,ms,++serial,false};
        last_event=ms;
        if (projected.contains(id) && projected.at(id).step<=step) projected.erase(id);
    } else if (text.starts_with("initInstantRaceCarStrategy: car ")) {
        static const std::regex re(R"(^initInstantRaceCarStrategy: car (\S+) ([a-f0-9-]+) initialized, (\d+) laps planned, fuel ([0-9.]+))");
        if (match(re)) {
            auto& c=entries[uid(v[2])];
            c["car_model"]=v[1].str();
            c["planned_laps"]=std::stoi(v[3]);
            c["planned_fuel_raw"]=std::stod(v[4]);
        }
    } else if (text.starts_with("FUEL car ")) {
        static const std::regex re(R"(^FUEL car ([a-f0-9-]+) setup with ([0-9.]+) L)");
        if (match(re)) entries[uid(v[1])]["setup_litres"]=std::stod(v[2]);
    } else if (text.find("Graphics Update TYRE:")!=text.npos) {
        static const std::regex re(R"(^\[VehicleSystem\]\[([a-f0-9-]+)\] Graphics Update TYRE: .F:([^,]+), R:([^\x60]+))");
        if (match(re)) {
            auto& c=entries[uid(v[1])];
            c["tyre_front"]=v[2].str(); c["tyre_rear"]=v[3].str(); c["tyre_event_ms"]=ms;
        }
    } else if (text.find("onCarLocationChange")!=text.npos) {
        static const std::regex re(R"(^\[([a-f0-9-]+)\] onCarLocationChange \w+ -> (\w+))");
        if (match(re)) {
            auto& c=entries[uid(v[1])];
            c["car_location"]=v[2].str(); c["in_pit"]=v[2].str()=="Pitlane";
            c["location_event_ms"]=ms;
        }
    }
}

bool Native::roster(const Race& r, Id& player) const {
    if (conflict || r.ambiguous || r.grid.empty()) return false;
    std::set<int> numbers;
    player.clear();
    for (const auto& [_,id]:r.grid) {
        if (!entries.contains(id)) return false;
        const auto& c=entries.at(id);
        if (!c.contains("ai") || !c.contains("car_number") ||
            !numbers.insert(c.at("car_number").get<int>()).second) return false;
        if (!c.at("ai").get<bool>()) {
            if (!player.empty()) return false;
            player=id;
        }
    }
    return !player.empty() && std::ssize(numbers)==std::count_if(entries.begin(),entries.end(),
        [](const auto& e){return e.second.contains("ai");});
}

bool Native::matches(const Race& race,const Memory& m) const {
    Id player;
    if (!roster(race,player) || player!=m.player || m.status!=2 || m.motion.size()!=race.grid.size())
        return false;
    for (const auto& [_,id]:race.grid) if (!m.motion.contains(id)) return false;
    return true;
}

void Native::observe(const Race& r,const Memory& m) {
    const auto* profile=gates(m);
    if (!profile || !green || end || !matches(r,m) || m.stamp<green ||
        !venue.starts_with(m.meta.value("track","")+" ")) {
        previous.clear(); previous_ms=0;
        if (!end) projected.clear();
        return;
    }
    for (const auto& [id,motion]:m.motion) {
        auto p=motion.at("xyz").get<std::array<double,3>>();
        auto a=previous[id];
        previous[id]=p;
        if (!previous_ms || m.stamp<=previous_ms || m.stamp-previous_ms>800) continue;
        int step=profile==brands?-1:0;
        if (logged.contains(id)) step=logged.at(id).step+1;
        if (projected.contains(id)) step=projected.at(id).step+1;
        if (planned>0 && step/3>=planned) continue;
        const auto& g=profile[(step+3)%3];
        if (std::abs(p[1]-g.y)>7 || std::hypot(p[0]-g.x,p[2]-g.z)>35) continue;
        auto side=[&](const auto& q){return (q[0]-g.x)*g.dx+(q[2]-g.z)*g.dz;};
        double from=side(a), to=side(p);
        if (from>=0 || to<0 || std::hypot(p[0]-a[0],p[2]-a[2])>0.15*(m.stamp-previous_ms)+0.5) continue;
        const double fraction=(-from)/(to-from);
        double dx=a[0]+fraction*(p[0]-a[0])-g.x, dz=a[2]+fraction*(p[2]-a[2])-g.z;
        if (std::hypot(dx,dz)>16 || std::abs(a[1]-g.y)>8) continue;
        auto time=previous_ms+uint64_t(std::llround((m.stamp-previous_ms)*(-from)/(to-from)));
        projected[id]={step,time,++serial,true};
    }
    previous_ms=m.stamp;
}

void Native::enrich(Json& out,const Race& r,const Memory& m) const {
    out["phase"]=phase; out["ended"]=end!=0; out["run"]=game_ms;
    out["session"]={{"venue",venue},{"planned_laps",planned},{"green_ms",green},{"end_ms",end}};
    out["native_event_ms"]=last_event;
    uint64_t latest=0;
    for (auto& [_,cp]:logged) latest=std::max(latest,cp.ms);
    out["log_checkpoint_ms"]=latest;
    out["season_matched"]=!season.empty();
    out["results_matched"]=!results.empty();
    out["ranks_ms"]=last_event;
    out["log_age_ms"]=m.stamp>=last_event && last_event?Json(m.stamp-last_event):Json(nullptr);
    Id player;
    if (!roster(r,player)) {
        if (conflict) out["identity_conflict"]=true;
        return;
    }
    const bool verified=matches(r,m);
    out["grid_confirmed"]=true; out["motion_matched"]=verified;
    out["identity_conflict"]=m.status==2 && !verified && !end;
    if (verified) out["unmatched_motion"]=Json::array();
    bool estimate=verified && !end && !projected.empty() && results.empty();
    out["position_source"]=!results.empty()?"result":estimate?"motion_gate":logged.empty()?"grid":"log_checkpoint";
    out["gate_track_supported"]=gates(m)!=nullptr && venue.starts_with(m.meta.value("track","")+" ");
    std::map<Id,int> grid,reported;
    std::map<Id,Crossing> marks;
    std::vector<Id> order;
    for (const auto& [slot,id]:r.grid) {
        grid[id]=slot+1;
        order.push_back(id);
        marks[id]=logged.contains(id)?logged.at(id):Crossing{};
    }
    auto sort_order=[&]{
        std::sort(order.begin(),order.end(),[&](const Id& a,const Id& b){
            auto x=marks.at(a),y=marks.at(b);
            if (x.step!=y.step) return x.step>y.step;
            if (x.ms!=y.ms) return x.ms<y.ms;
            if (x.serial!=y.serial) return x.serial<y.serial;
            return grid.at(a)<grid.at(b);
        });
    };
    sort_order();
    int pos=0;
    for (const auto& id:order) reported[id]=++pos;
    if (estimate) {
        for (const auto& [id,p]:projected) if (marks.contains(id) && p.step>marks.at(id).step) marks[id]=p;
        sort_order();
    }
    if (!results.empty()) std::sort(order.begin(),order.end(),[&](const Id& a,const Id& b){
        return results.at(a).at("position")<results.at(b).at("position");
    });
    auto& cars=out["cars"];
    cars=Json::array();
    pos=0;
    Id ahead;
    uint64_t stamp{};
    for (const auto& id:order) {
        Json c=entries.at(id);
        if (season.contains(id)) c.update(season.at(id));
        c["player"]=id==player;
        c["vehicle_id"]=id;
        c["grid"]=grid.at(id); c["position"]=++pos;
        c["log_position"]=reported.at(id);
        c["places_gained"]=grid.at(id)-pos;
        c["motion"]=nullptr;
        if (verified) {
            c["motion"]=m.motion.at(id);
            if (id==player) c["physics"]=m.physics;
            else {
                const auto& p=m.motion.at(id).at("xyz");
                const auto& a=m.motion.at(player).at("xyz");
                double d2=0;
                for (size_t k=0;k<3;++k) {
                    double diff=p[k].get<double>()-a[k].get<double>();
                    d2+=diff*diff;
                    c["motion"]["relative_xyz"].push_back(diff);
                }
                c["motion"]["distance_to_player_m"]=std::sqrt(d2);
            }
        }
        c["laps"]=Json::array();
        int best=0,last=0;
        if (r.laps.contains(id)) for (const auto& [_,lap]:r.laps.at(id)) {
            c["laps"].push_back(lap);
            last=lap.at("time_ms");
            if (!best || last<best) best=last;
        }
        if (best) {
            c["best_lap_time"]=lap_text(best); c["last_lap_time"]=lap_text(last);
            c["best_lap_ms"]=best; c["last_lap_ms"]=last;
        }
        const auto cp=marks.at(id);
        c["total_laps"]=c["laps"].size();
        if (cp.ms) {
            stamp=std::max(stamp,cp.ms);
            c["checkpoint_ms"]=cp.ms;
            c["checkpoint_source"]=cp.inferred?"motion_gate":"log";
            c["checkpoint_sector"]=cp.step<0?0:cp.step%3+1;
            c["checkpoint_lap"]=cp.step<0?0:cp.step/3+1;
            c["total_laps"]=std::max(c["laps"].size(),size_t((cp.step+1)/3));
            if (cp.ms>=green) c["checkpoint_elapsed_ms"]=cp.ms-green;
            auto lead=marks.at(order.front());
            if (results.empty() && lead.step==cp.step) c["checkpoint_gap_ms"]=cp.ms-lead.ms;
            if (results.empty() && !ahead.empty() && marks.at(ahead).step==cp.step)
                c["checkpoint_interval_ms"]=cp.ms-marks.at(ahead).ms;
        }
        if (logged.contains(id)) {
            const auto& log=logged.at(id);
            c["log_checkpoint_ms"]=log.ms;
            if (log.step>=0 && r.splits.contains(id) && r.splits.at(id).contains(log.step/3)) {
                const auto& split=r.splits.at(id).at(log.step/3);
                c["partial_lap"]=log.step/3+1;
                for (int i=0;i<3;++i) {
                    // Lap one may contain the entire pre-start wait or an opening line crossing.
                    bool known=i<=log.step%3 && split[i]>0 && (log.step>=3 || i!=0);
                    c["partial_sectors_ms"].push_back(known?Json(split[i]):Json(nullptr));
                }
            }
        }
        if (results.contains(id)) c.update(results.at(id));
        ahead=id;
        cars.push_back(std::move(c));
    }
    out["ranks_ms"]=!results.empty()?end:stamp?stamp:green;
}
}
