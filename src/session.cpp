// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#include "session.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>

namespace evo {
using View = std::string_view;
namespace {
void require(bool ok) {
    if (!ok) throw std::invalid_argument("Invalid EVO record");
}
Id normalize(View input) {
    Id s;
    for (char c : input) {
        if (c == '-' || c == '{' || c == '}') continue;
        if (c >= 'A' && c <= 'F') c = char(c + 32);
        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'f')) return {};
        s += c;
    }
    if (s.size() != 32 || s.find_first_not_of('0') == Id::npos) return {};
    return s;
}
int integer(View s) {
    int n{};
    auto r = std::from_chars(s.data(), s.data()+s.size(), n);
    require(r.ec == std::errc{} && r.ptr == s.data()+s.size() && n >= 0);
    return n;
}
int lap_ms(View s) {
    auto sep = s.find(':');
    require(sep != View::npos && sep + 7 == s.size() && s[sep+3] == '.');
    int m = integer(s.substr(0,sep)), sec = integer(s.substr(sep+1,2));
    require(m < 10000 && sec < 60);
    return m*60000 + sec*1000 + integer(s.substr(sep+4));
}
std::vector<std::string> words(const std::string& s) {
    std::istringstream stream(s);
    std::vector<std::string> out;
    for (std::string x; stream >> x;) out.push_back(x);
    return out;
}
Json unpack(const std::vector<std::string>& fields, const Json& values) {
    require(values.is_array() && fields.size() == values.size());
    Json out = Json::object();
    for (size_t i=0; i<fields.size(); ++i) out[fields[i]] = values[i];
    return out;
}
template<typename T> T read(const void* buf, size_t offset) {
    T out;
    std::memcpy(&out, static_cast<const char*>(buf)+offset, sizeof(out));
    return out;
}
Id uid(const void* buf, size_t offset) {
    auto a = read<uint64_t>(buf,offset), b = read<uint64_t>(buf,offset+8);
    if (!a && !b) return {};
    char value[33];
    std::snprintf(value, sizeof value, "%016llx%016llx",
                  static_cast<unsigned long long>(a), static_cast<unsigned long long>(b));
    return value;
}
}

void Race::gameplay(View line) {
    if (line.starts_with("RACE GRID: ")) {
        line.remove_prefix(11);
        if (line.size() < 33 || line[16] != '-') return;
        Id id = normalize(line.substr(0,33));
        auto at = line.find("Position: ");
        require(!id.empty() && at != View::npos);
        auto pos = line.substr(at+10);
        int slot = integer(pos.substr(0,pos.find_first_not_of("0123456789")));
        if (slot == 0) *this = Race{};
        if (slot >= 60 || slot != int(grid.size()) ||
            std::any_of(grid.begin(),grid.end(),[&](auto& entry){return entry.second==id;})) {
            ambiguous = true;
            binding.clear();
            grid.clear();
            return;
        }
        grid.emplace(slot, id);
        return;
    }
    const bool split = line.starts_with("Split completed for car ");
    if (ended || (!split && !line.starts_with("New lap carId "))) return;
    line.remove_prefix(split ? 24 : 14);
    require(line.size() >= 35 && line.substr(33,2)==": ");
    auto id = normalize(line.substr(0,33));
    require(!id.empty());
    line.remove_prefix(35);
    if (split) {
        const auto ms = line.find(" ms, splitindex "), end = line.find(") lap:");
        require(line.starts_with("(") && ms!=View::npos && end!=View::npos);
        int duration = integer(line.substr(1,ms-1));
        int index = integer(line.substr(ms+16, end-ms-16));
        auto lap = line.substr(end+6);
        int number = integer(lap.substr(0,lap.find_first_not_of("0123456789")));
        require(index < 3 && number < 100000);
        latest_lap[id] = number;
        splits[id][number][index] = duration;
        return;
    }
    if (!latest_lap.contains(id)) return;
    int number = latest_lap.at(id);
    if (laps[id].contains(number)) return;
    int duration = lap_ms(line.substr(0,line.find_first_of(" \t\r")));
    auto times = splits[id][number];
    Json event = {{"lap",number+1},{"time_ms",duration},{"sectors_ms",nullptr},
                  {"sector_1_source",nullptr}};
    if (times[1]>0 && times[2]>0 && int64_t(times[1])+times[2]<duration) {
        int first = duration-times[1]-times[2];
        if (first == times[0] || number==0) {
            event["sector_1_source"] = first==times[0] ? "log" : "lap_minus_s2_s3";
            times[0] = first;
            event["sectors_ms"] = times;
        }
    }
    laps[id][number] = std::move(event);
    splits[id].erase(number);
}

void Race::hud(View kind, const Json& data, uint64_t stamp) {
    if (kind=="schema") {
        decltype(fields) next;
        for (const auto& [k,v]:data.items()) next[k]=words(v.get<std::string>());
        for (auto k:{"board","current","session","map","relative","radar"}) require(next.contains(k));
        fields=std::move(next);
        return;
    }
    const bool full = kind=="sample";
    require(full || kind=="fast");
    if (ended) return;
    Json info, current;
    if (full) {
        info=unpack(fields.at("session"),data.at("session"));
        current=unpack(fields.at("current"),data.at("current"));
        if (info.at("phase_name")=="Ended") {
            session=info;
            ended=true;
            radar.clear();
            return;
        }
    }
    const auto& rows=data.at(full?"board":"ranks");
    if (rows.empty()) {
        if (full) { session=info; confirmed_boards=0; }
        return;
    }
    require(rows.is_array() && rows.size()<=60);
    Board next;
    std::set<int> positions;
    Grid trial;
    int focus_count=0;
    Id focused;
    static const std::vector<std::string> rank_fields={"car_number","pos","total_laps","num_pits"};
    for (auto& row:rows) {
        Json car=unpack(full?fields.at("board"):rank_fields,row);
        int n=car.at("car_number"), pos=car.at("pos");
        require(n>=0 && !next.contains(n) && pos>=0 && pos<int(rows.size()) && positions.insert(pos).second);
        if (full) {
            if (grid.contains(pos)) trial[n]=grid.at(pos);
            if (car.at("focused")==true && grid.contains(pos)) {
                ++focus_count;
                focused=grid.at(pos);
            }
            if (!binding.empty() && (!board.contains(n) ||
                board.at(n).at("first_name")!=car.at("first_name") ||
                board.at(n).at("last_name")!=car.at("last_name"))) {
                ambiguous=true;
                binding.clear();
            }
        } else if (board.contains(n)) {
            auto merged=board.at(n);
            merged.update(car);
            car=std::move(merged);
        }
        next[n]=std::move(car);
    }
    if (!binding.empty()) {
        require(binding.size()==next.size());
        for (const auto& [n,_]:binding) require(next.contains(n));
    }
    if (full) {
        for (const auto& row:data.at("map")) {
            const auto p=unpack(fields.at("map"),row);
            int n=p.at("car_number");
            if (next.contains(n)) {
                next[n]["in_pit"]=p.at("in_pit");
                next[n]["map_xy"]={p.at("coord_x"),p.at("coord_y")};
                next[n]["angle"]=p.at("car_angle");
            }
        }
        for (const auto& row:data.at("relative")) {
            auto p=unpack(fields.at("relative"),row);
            int n=p.at("car_number");
            if (next.contains(n)) next[n]["relative_gap"]=p.at("time_gap");
        }
    } else {
        for (const auto& p:data.at("pit")) {
            int n=p.at(0);
            if (next.contains(n)) next[n]["in_pit"]=p.at(1);
        }
    }
    Board nearby;
    for (const auto& row:data.at("radar")) {
        const auto p=unpack(fields.at("radar"),row);
        auto id=normalize(p.at("car_id").get<std::string>());
        for (auto& [n,key]:binding) if (key==id)
            nearby[n]={p.at("relative_dist_x"),p.at("relative_dist_y")};
    }
    if (full) {
        const auto pid=normalize(current.at("player_car_id").get<std::string>());
        const auto fid=normalize(current.at("focused_car_id").get<std::string>());
        if (!player.empty() && pid!=player) {
            ambiguous=true;
            binding.clear();
        }
        if (!ambiguous && binding.empty() && info.at("phase_name").get<std::string>().starts_with("Start_")) {
            if (focus_count==1 && !pid.empty() && focused==pid && pid==fid &&
                trial.size()==grid.size() && trial.size()==next.size()) {
                if (trial!=candidate || player!=pid) confirmed_boards=0;
                if (confirmed_boards) for (const auto& [n,c]:next) {
                    if (!board.contains(n) || !board.at(n).contains("first_name") ||
                        board.at(n).at("first_name")!=c.at("first_name") ||
                        board.at(n).at("last_name")!=c.at("last_name")) confirmed_boards=0;
                }
                candidate=trial;
                player=pid;
                if (++confirmed_boards>=2) binding=trial;
            } else confirmed_boards=0;
        }
        session=std::move(info);
        full_time=stamp;
    }
    radar=std::move(nearby);
    rank_time=stamp;
    board=std::move(next);
}

void Memory::update(uint64_t t, const void* g, const void* p, const void* s) {
    const int state=read<int>(g,4);
    if (state!=2) { *this=Memory{}; status=state; return; }
    Id owner=uid(g,24);
    bool driving=!owner.empty() && owner==uid(g,8);
    int lap_now=read<int>(g,2384), now=read<int>(g,188);
    if (!driving || owner!=player || t<stamp || t-stamp>300 ||
        lap_now!=lap || now<clock || int64_t(now)-clock>300 || now<=0) history.clear();
    stamp=t;
    clock=now;
    lap=lap_now;
    status=state;
    player=owner;
    physics=nullptr;
    if (s) {
        auto str=[s](int offset,size_t size) {
            const char* ptr=static_cast<const char*>(s)+offset;
            return std::string(ptr,strnlen_s(ptr,size));
        };
        meta={{"version",str(15,15)},{"track",str(136,33)},{"layout",str(169,33)}};
    }
    if (p && driving) {
        physics={{"gear_raw",read<int>(p,16)},{"rpm",read<int>(p,20)}};
        int offset=4;
        for (auto k:{"gas","brake","fuel_l","gear","rpm","steering","speed_kmh",
                      "vx","vy","vz","gx","gy","gz","slip_fl","slip_fr","slip_rl","slip_rr"}) {
            if (offset!=16 && offset!=20) {
                float value=read<float>(p,offset);
                if (std::isfinite(value)) physics[k]=value;
            }
            offset+=4;
        }
    }
    motion.clear();
    for (size_t slot=0; slot<60; ++slot) {
        auto id=uid(g,3940+16*slot);
        if (id.empty()) continue;
        if (motion.contains(id)) { motion.clear(); history.clear(); return; }
        size_t off=3124+12*slot;
        double x=read<float>(g,off), y=read<float>(g,off+4), z=read<float>(g,off+8);
        if (!(std::abs(x)<1e7 && std::abs(y)<1e7 && std::abs(z)<1e7)) continue;
        Json m={{"xyz",{x,y,z}},{"speed_kmh",nullptr},{"speed_source",nullptr}};
        if (id==player && physics.contains("speed_kmh")) {
            m["speed_kmh"]=physics.at("speed_kmh");
            m["speed_source"]="physics";
        } else if (driving && now>0 && (x || y || z)) {
            auto& q=history[id];
            if (q.empty() || now!=q.back().clock) q.push_back({now,x,y,z});
            while (q.size()>1 && now-q[1].clock>=220) q.pop_front();
            auto a=q.front();
            int dt=now-a.clock;
            if (dt>=220 && dt<=500) {
                double v=3600*std::hypot(x-a.x,y-a.y,z-a.z)/dt;
                if (v<=500) {
                    m["speed_kmh"]=v;
                    m["speed_source"]="estimated";
                    m["estimated_velocity_mps"]={1000*(x-a.x)/dt,1000*(y-a.y)/dt,1000*(z-a.z)/dt};
                    m["estimate_window_ms"]=dt;
                }
            }
        }
        motion[id]=std::move(m);
    }
    std::erase_if(history,[&](auto& entry){return !motion.contains(entry.first);});
}

void Session::line(View text) {
    constexpr View game="[gameplay] [info] ";
    auto prefix=text.find("] ");
    if (prefix==View::npos || !text.starts_with("[")) return;
    auto timestamp=text.substr(1,prefix-1);
    text.remove_prefix(prefix+2);
    if (text.starts_with(game) || text.starts_with("[server] [info] ")) {
        auto channel=text.starts_with(game)?game:View("[server] [info] ");
        native.parse(race,channel,text.substr(channel.size()),log_ms(timestamp));
    }
    if (text.starts_with(game)) {
        race.gameplay(text.substr(game.size()));
        return;
    }
    if (!text.starts_with("[gameface] [info] ")) return;
    const auto start=text.find("EWSR_HUD2 ");
    if (start==View::npos) return;
    text.remove_prefix(start+10);
    const auto sep=text.find('|'), end=text.rfind("|END");
    require(sep!=View::npos && end!=View::npos && end>sep);
    std::istringstream header{std::string(text.substr(0,sep))};
    uint64_t run,seq,t;
    unsigned index,count;
    std::string kind;
    require(bool(header>>run>>seq>>t>>kind>>index>>count) && run && seq && count<=512 && index<count);
    auto group=std::to_string(run)+"/"+std::to_string(seq)+"/"+std::to_string(t)+"/"+kind+"/"+std::to_string(count);
    if (index==0) {
        if (part) ++errors;
        key=group; part=0; message.clear();
    }
    require(group==key && index==part && end-sep<=1025);
    message.append(text.substr(sep+1,end-sep-1));
    if (++part!=count) return;
    part=0;
    auto data=Json::parse(message, [](int depth,Json::parse_event_t,const Json&){
        require(depth<=32);
        return true;
    });
    if (kind=="schema") {
        if (race.run && run!=race.run) race=Race{};
        race.run=run;
    } else {
        require(run==race.run);
        if (seq<=race.seq) return;
        if (seq>race.seq+1) { ++skipped; race.confirmed_boards=0; }
    }
    race.hud(kind,data,t);
    if (kind!="schema") race.seq=seq;
}

void Session::feed(View bytes) {
    while (!bytes.empty()) {
        auto end=bytes.find('\n');
        auto fragment=bytes.substr(0,end);
        if (partial.size()+fragment.size()>65536) {
            if (!skipping) ++errors;
            skipping=true;
            partial.clear();
        }
        if (!skipping) partial.append(fragment);
        if (end==View::npos) return;
        if (!skipping) {
            try { line(partial); }
            catch (const std::bad_alloc&) {throw;}
            catch (const std::exception&) {++errors; part=0; race.confirmed_boards=0;}
        }
        partial.clear();
        skipping=false;
        bytes.remove_prefix(end+1);
    }
}

void Session::update(uint64_t t,const void* g,const void* p,const void* s) {
    memory.update(t,g,p,s);
    native.observe(race,memory);
}

Json Session::snapshot(bool live) const {
    const auto& r=race;
    const auto& m=memory;
    bool bound=!r.binding.empty() && !r.ambiguous;
    const bool stale=live && m.status==2 && (!r.rank_time ||
        (m.stamp>r.rank_time ? m.stamp-r.rank_time : r.rank_time-m.stamp)>5000);
    bool verified=bound && !stale && m.status==2 && m.player==r.player && m.motion.size()==r.binding.size();
    for (auto& [n,id]:r.binding) verified=verified && m.motion.contains(id);
    bool conflicted=bound && m.status==2 && !verified && !r.ended;
    Json out={{"abi",1},{"mode",live?"live":"manual"},{"run",r.run},{"seq",r.seq},
        {"phase",r.session.is_object()?r.session.value("phase_name",""):""},
        {"session",r.session},{"ended",r.ended},{"track",m.meta},{"memory_status",m.status},
        {"timing_ms",r.full_time},{"ranks_ms",r.rank_time},{"motion_ms",m.stamp},
        {"rejected",errors},{"sequence_gaps",skipped},{"grid_confirmed",bound},{"hud_stale",stale},
        {"motion_matched",verified},{"identity_conflict",r.ambiguous||conflicted},
        {"cars",Json::array()},{"unmatched_motion",Json::array()}};
    auto& cars=out["cars"];
    for (auto& [number,raw]:r.board) {
        Json car=raw;
        car["position"]=raw.at("pos").get<int>()+1;
        car.erase("pos");
        car["vehicle_id"]=nullptr;
        car["player"]=nullptr;
        car["motion"]=nullptr;
        car["laps"]=Json::array();
        if (bound && !conflicted) {
            const auto& id=r.binding.at(number);
            car["vehicle_id"]=id;
            car["player"]=(id==r.player);
            for (auto& [slot,v]:r.grid) if (v==id) car["grid"]=slot+1;
            if (r.laps.contains(id)) for (auto& [_,lap]:r.laps.at(id)) car["laps"].push_back(lap);
            if (r.radar.contains(number)) car["radar_xy"]=r.radar.at(number);
            if (verified) {
                car["motion"]=m.motion.at(id);
                if (id==m.player) car["physics"]=m.physics;
            }
        }
        cars.push_back(std::move(car));
    }
    std::sort(cars.begin(),cars.end(),[](const Json& a,const Json& b){
        return a.at("position")<b.at("position");
    });
    if (!verified) for (auto& [id,motion]:m.motion) {
        Json car={{"vehicle_id",id},{"motion",motion},{"player",id==m.player}};
        if (id==m.player) car["physics"]=m.physics;
        out["unmatched_motion"].push_back(std::move(car));
    }
    if (cars.empty()) for (auto& [slot,id]:r.grid) {
        Json car={{"grid",slot+1},{"vehicle_id",id},{"car_number",nullptr},{"laps",Json::array()}};
        if (r.laps.contains(id)) for (auto& [_,lap]:r.laps.at(id)) car["laps"].push_back(lap);
        cars.push_back(std::move(car));
    }
    out["sdk_version"]=XSM_VERSION;
    if (r.board.empty() && native.game_ms) native.enrich(out,r,m);
    return out;
}
}
