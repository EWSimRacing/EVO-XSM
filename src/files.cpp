// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#include "session.hpp"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <stdexcept>

namespace evo {
namespace {
using View=std::string_view;
void check(bool ok) {if (!ok) throw std::invalid_argument("Unmatched EVO data");}
std::string id(uint64_t a,uint64_t b) {
    char hex[33];
    std::snprintf(hex,sizeof hex,"%016llx%016llx",a,b);
    return hex;
}
uint64_t half(const Json& v) {
    auto s=v.get<std::string>();
    return std::stoull(s);
}
std::string compact(std::string s) { std::erase(s,'-'); return s; }

// Only the observed fields of a local EVO sessionresults record. Skip unrelated fields.
struct Record {
    std::map<unsigned,uint64_t> numbers;
    std::map<unsigned,std::vector<View>> strings;
    static uint64_t read(View& bytes) {
        uint64_t value{};
        for (int shift=0;shift<64;shift+=7) {
            check(!bytes.empty());
            unsigned b=static_cast<unsigned char>(bytes.front());
            bytes.remove_prefix(1);
            check(shift<63 || b<2);
            value|=uint64_t(b&127)<<shift;
            if (!(b&128)) return value;
        }
        throw std::invalid_argument("varint");
    }
    explicit Record(View bytes) {
        unsigned count=0;
        while (!bytes.empty()) {
            check(++count<=4096);
            auto tag=read(bytes);
            check(tag>=8 && tag<=0xffffffff);
            unsigned key=unsigned(tag>>3), type=unsigned(tag&7);
            if (!type) {numbers[key]=read(bytes); continue;}
            check(type==1 || type==2 || type==5);
            auto size=type==2?read(bytes):(type==1?8:4);
            check(size<=bytes.size());
            if (type==2) strings[key].push_back(bytes.substr(0,size));
            bytes.remove_prefix(size);
        }
    }
    std::string str(unsigned key) const {
        const auto& list=strings.at(key);
        check(list.size()==1);
        return std::string(list.front());
    }
};
int ms(const std::string& s) {
    int m,t,f;
    check(sscanf_s(s.c_str(),"%5d:%2d.%3d",&m,&t,&f)==3 && m>=0 && m<10000 && t>=0 && t<60 && f>=0);
    return m*60000+t*1000+f;
}
}

bool Native::attach_season(const Race& r,View bytes) {
    Id player;
    if (!roster(r,player) || bytes.empty() || bytes.size()>season_limit) return false;
    try {
        const auto s=Json::parse(bytes,[](int depth,Json::parse_event_t,const Json&){
            check(depth<64); return true;
        });
        const auto& cache=s.at("season_cache");
        auto ev=std::to_string(cache.at("current_event_id").get<int>());
        auto session=std::to_string(cache.at("current_session_id").get<int>());
        const auto& scene=s.at("event_map").at(ev).at("session_map").at(session).at("scene");
        check(venue==scene.at("track_content_data").at("name").get<std::string>()+" "+
              scene.at("track_layout_name").get<std::string>());
        const auto& list=s.at("entrylist");
        const auto& event=s.at("event_mutable_data").at(ev);
        std::map<std::string,const Json*> drivers;
        std::map<std::string,std::string> seats;
        std::map<std::string,int> numbers;
        for (const auto& d:list.at("drivers")) check(drivers.emplace(d.at("driver_key").get<std::string>(),&d).second);
        for (const auto& c:event.at("cars"))
            check(numbers.emplace(c.at("registration_key").get<std::string>(),c.at("assigned_car_number").get<int>()).second);
        for (const auto& c:event.at("session_mutable_data").at(session).at("cars")) {
            const auto& keys=c.at("usable_driver_keys");
            check(keys.size()==1 && seats.emplace(c.at("registration_key").get<std::string>(),keys.at(0).get<std::string>()).second);
        }
        std::map<Id,Json> next;
        std::map<Id,std::string> keys;
        for (const auto& c:list.at("cars")) {
            auto reg=c.at("registration_key").get<std::string>();
            const auto& state=c.at("car_final_states").at(0);
            const auto& body=state.at("body");
            auto u=id(half(body.at("pguid").at("a")),half(body.at("pguid").at("b")));
            const auto& d=*drivers.at(seats.at(reg));
            check(entries.at(u).at("car_number")==numbers.at(reg) && !next.contains(u));
            auto name=d.at("first_name").get<std::string>()+" "+d.at("last_name").get<std::string>();
            check(entries.at(u).at("driver_name")==name);
            Json data=Json::object();
            for (auto k:{"first_name","last_name","nick_name","nation","overall_strength"})
                if (d.contains(k)) data[k]=d.at(k);
            if (u!=player) {
                for (auto k:{"strength","consistency","aggression","strategy","accuracy","mentalStrength",
                            "aggressivness_category","cornering_push","braking_push","trailbraking_skill",
                            "traction_skill","rain_skill","trait_seed","downforce_trust"})
                    if (d.at("ai").contains(k)) data["ai_profile"][k]=d.at("ai").at(k);
                keys[u]=compact(seats.at(reg));
                data["driver_key"]=keys[u];
            }
            for (auto k:{"performance_index","ballast","restrictor"}) if (state.contains(k)) data[k]=state.at(k);
            if (body.contains("path")) data["car_preset"]=body.at("path");
            next[u]=std::move(data);
        }
        check(next.size()==r.grid.size());
        for (auto& [_,u]:r.grid) check(next.contains(u));
        season.swap(next); driver_keys.swap(keys);
        return true;
    } catch (const std::exception&) {return false;}
}

bool Native::attach_results(const Race& r,View bytes) {
    Id player;
    if (!end || !green || !roster(r,player) || bytes.empty() || bytes.size()>results_limit) return false;
    try {
        Record root(bytes);
        check(root.str(3)=="Race" && root.str(4)+" "+root.str(5)==venue+" Race");
        std::map<int,Id> numbers;
        for (auto& [_,u]:r.grid) numbers[entries.at(u).at("car_number").get<int>()]=u;
        std::map<Id,Json> next;
        std::set<int> positions;
        auto& records=root.strings.at(10);
        check(records.size()==r.grid.size());
        for (auto bytes_row:records) {
            Record row(bytes_row);
            check(row.numbers[17]<=0x7fffffff && row.numbers[10]<records.size());
            const auto& u=numbers.at(int(row.numbers[17]));
            int position=1+int(row.numbers[10]);
            check(!next.contains(u) && positions.insert(position).second);
            check(entries.at(u).at("driver_name")==row.str(11)+" "+row.str(12));
            check(row.numbers[100]==r.laps.at(u).size());
            auto total=row.str(103);
            auto elapsed=ms(total);
            if (row.strings.contains(102)) {
                int best=ms(row.str(102));
                const auto& laps=r.laps.at(u);
                check(std::any_of(laps.begin(),laps.end(),[&](const auto& l){return l.second.at("time_ms")==best;}));
            }
            Json data={{"position",position},{"nation",row.str(13)},{"car_brand",row.str(15)},
                       {"car_name",row.str(16)},{"total_time",total},{"total_ms",elapsed},
                       {"gap_ms",row.strings.contains(104)?ms(row.str(104)):0},
                       {"interval_ms",row.strings.contains(105)?ms(row.str(105)):0}};
            if (u!=player) {
                Record driver(row.strings.at(1).at(0));
                auto key=id(driver.numbers.at(1),driver.numbers.at(2));
                check(!driver_keys.contains(u) || key==driver_keys.at(u));
                data["driver_key"]=key;
            }
            if (row.strings.contains(102)) {
                data["best_lap_time"]=row.str(102);
                data["best_lap_ms"]=ms(row.str(102));
            } else {
                data["best_lap_time"]=nullptr; data["best_lap_ms"]=nullptr;
            }
            for (auto value:row.strings[101]) data["best_sectors_ms"].push_back(ms(std::string(value)));
            next[u]=std::move(data);
        }
        results.swap(next);
        return true;
    } catch (const std::exception&) {return false;}
}
}
