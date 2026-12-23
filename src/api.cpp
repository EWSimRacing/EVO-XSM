// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#include "evo_xsm.h"
#include "session.hpp"
#include "page_read.hpp"
#include <windows.h>
#include <shlobj.h>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <memory>
#include <cstring>
#include <stdexcept>

namespace {
namespace fs = std::filesystem;
using evo::Page;
constexpr auto season_error="Season exceeds 8 MiB";
constexpr auto results_error="Results exceed 1 MiB";
uint64_t unix_ms() {
    using namespace std::chrono;
    return static_cast<uint64_t>(duration_cast<milliseconds>(
        system_clock::now().time_since_epoch()).count());
}
fs::path saved_logs() {
    PWSTR path=nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_SavedGames,0,nullptr,&path))) return {};
    fs::path dir(path);
    CoTaskMemFree(path);
    return dir / L"ACE" / L"Logs";
}
fs::path newest(const fs::path& dir) {
    if (dir.empty() || !fs::is_directory(dir)) return {};
    fs::path best;
    for (const auto& file:fs::directory_iterator(dir)) {
        auto name=file.path().filename();
        if (name.native().starts_with(L"log-") && name.extension()==L".txt" &&
            name>best && file.is_regular_file()) best=name;
    }
    return best.empty() ? fs::path{} : dir/best;
}
struct Handle {
    HANDLE value;
    ~Handle() { if (value && value!=INVALID_HANDLE_VALUE) CloseHandle(value); }
};
template<size_t N>
Page mapping(const wchar_t* name, std::array<char,N>& dst) {
    Handle handle{OpenFileMappingW(FILE_MAP_READ,FALSE,name)};
    if (!handle.value) return Page::missing;
    const void* view=MapViewOfFile(handle.value,FILE_MAP_READ,0,0,N);
    if (!view) return Page::missing;
    auto valid=evo::stable_page(dst,[view](auto& bytes){
        std::memcpy(bytes.data(),view,N);
        MemoryBarrier();
    });
    UnmapViewOfFile(view);
    return valid;
}
}

struct xsm_reader {
    bool live{};
    evo::Session state;
    std::string cache;
    const char* error="";
    fs::path preferred, folder, current;
    uint64_t next_scan{}, offset{}, last_read{};
    uint32_t packet{};
    bool has_packet{};
    bool season_warned{}, results_warned{};

    void reset() {
        state=evo::Session{};
        current.clear();
        offset=next_scan=last_read=next_files=file_run=file_end=0;
        has_packet=false;
        season_warned=results_warned=false;
        cache.clear();
    }
    void tail(uint64_t now) {
        if (now>=next_scan) {
            auto selected=preferred.empty()?newest(folder):preferred;
            if (selected!=current) { reset(); current=selected; }
            next_scan=now+1000;
        }
        if (current.empty()) return;
        Handle h{CreateFileW(current.c_str(),GENERIC_READ,
            FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,nullptr)};
        if (h.value==INVALID_HANDLE_VALUE) {
            if (GetLastError()==ERROR_FILE_NOT_FOUND) {
                if (offset) { state=evo::Session{}; offset=0; has_packet=false; }
                return;
            }
            throw std::runtime_error("log");
        }
        LARGE_INTEGER size{};
        if (!GetFileSizeEx(h.value,&size)) throw std::runtime_error("size");
        const uint64_t length=static_cast<uint64_t>(size.QuadPart);
        if (length<offset) { state=evo::Session{}; offset=0; has_packet=false; }
        if (offset==length) return;
        LARGE_INTEGER start{};
        start.QuadPart=static_cast<LONGLONG>(offset);
        if (!SetFilePointerEx(h.value,start,nullptr,FILE_BEGIN)) throw std::runtime_error("seek");
        std::array<char,65536> block;
        // Bound cold-start work per poll on unusually long logs.
        for (int i=0;i<64 && offset<length;++i) {
            DWORD received=0;
            if (!ReadFile(h.value,block.data(),DWORD(block.size()),&received,nullptr))
                throw std::runtime_error("read");
            if (!received) break;
            state.feed({block.data(),received});
            offset+=received;
        }
    }
    uint64_t next_files{}, file_run{}, file_end{};
    void files(uint64_t now) {
        auto& n=state.native;
        if (current.empty() || !n.game_ms || state.race.grid.empty()) return;
        if (file_run!=n.game_ms) {
            file_run=n.game_ms; next_files=0;
            season_warned=results_warned=false;
        }
        if (file_end!=n.end) { file_end=n.end; next_files=0; results_warned=false; }
        if (now<next_files) return;
        next_files=now+1000;
        auto base=current.parent_path().parent_path();
        auto load=[&](const fs::path& path,uint64_t expected,bool result) {
            Handle f{CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)};
            if (f.value==INVALID_HANDLE_VALUE) return;
            FILETIME ft{};
            LARGE_INTEGER size{};
            if (!GetFileTime(f.value,nullptr,nullptr,&ft) || !GetFileSizeEx(f.value,&size) ||
                size.QuadPart<=0) return;
            uint64_t modified=((uint64_t(ft.dwHighDateTime)<<32)|ft.dwLowDateTime)/10000;
            modified-=11644473600000ULL;
            if (modified+60000<expected || modified>expected+120000) return;
            if (uint64_t(size.QuadPart)>(result?evo::results_limit:evo::season_limit)) {
                bool& warned=result?results_warned:season_warned;
                if (!warned && !error[0]) {
                    error=result?results_error:season_error;
                    warned=true;
                }
                return;
            }
            std::string bytes(size_t(size.QuadPart),'\0');
            DWORD read{};
            if (!ReadFile(f.value,bytes.data(),DWORD(bytes.size()),&read,nullptr) || read!=bytes.size()) return;
            if (result) n.attach_results(state.race,bytes);
            else n.attach_season(state.race,bytes);
        };
        if (n.season.empty()) load(base/L"last_season.seasondefinition.json",n.game_ms,false);
        if (n.end && n.results.empty()) {
            for (auto stamp:{n.end,n.end+1000}) {
                auto seconds=std::time_t(stamp/1000);
                std::tm tm{};
                wchar_t file[80]{};
                if (!localtime_s(&tm,&seconds) &&
                    std::wcsftime(file,80,L"%y%m%d-%H%M_SP_Race.sessionresults",&tm))
                    load(base/L"Results"/file,n.end,true);
                if (!n.results.empty() || n.end/60000==(n.end+1000)/60000) break;
            }
        }
    }
    int drain(uint64_t now) {
        // Allow a completed session to publish its result after graphics stops.
        if (state.native.green && last_read && now<=last_read+15000 && !current.empty()) {
            state.memory=evo::Memory{};
            state.native.previous.clear();
            state.native.previous_ms=0;
            state.native.projected.clear();
            tail(now);
            files(now);
            return state.native.end?XSM_OK:XSM_WAITING;
        }
        reset();
        return XSM_WAITING;
    }
    template<class Read>
    int poll(Read read) {
        std::array<char,4900> g;
        std::array<char,800> p;
        std::array<char,208> s;
        const uint64_t now=unix_ms();
        const Page graphics=read(L"Local\\acevo_pmf_graphics",g);
        if (graphics==Page::busy) return XSM_WAITING;
        int32_t status=0;
        if (graphics==Page::ready) std::memcpy(&status,g.data()+4,sizeof status);
        // Another process may keep the mapping alive after EVO exits.
        // Do not reopen a previous race's log for an inactive mapping.
        if (status!=2) {
            if (has_packet && (status==0 || now>last_read+1000)) return drain(now);
            return XSM_WAITING;
        }
        uint32_t seq;
        std::memcpy(&seq,g.data(),4);
        if (!has_packet) {
            has_packet=true;
            packet=seq;
            last_read=now;
            return XSM_WAITING;
        }
        if (seq==packet && !state.memory.stamp)
            return state.native.green?drain(now):XSM_WAITING;
        Page physics=Page::missing, meta=Page::missing;
        if (seq!=packet) {
            physics=read(L"Local\\acevo_pmf_physics",p);
            meta=read(L"Local\\acevo_pmf_static",s);
            if (physics==Page::busy || meta==Page::busy) return XSM_WAITING;
        }
        tail(now);
        files(now);
        if (!has_packet || seq!=packet) {
            state.update(now,g.data(),physics==Page::ready?p.data():nullptr,meta==Page::ready?s.data():nullptr);
            packet=seq;
            has_packet=true;
            last_read=now;
        }
        if (now>last_read+1000) return drain(now);
        return state.memory.status==2 ? XSM_OK : XSM_WAITING;
    }
};

namespace {
template<class Fn>
int guard(xsm_reader* r, Fn action) noexcept {
    if (!r) return XSM_INVALID;
    r->error="";
    try {
        int code=action();
        if (code==XSM_INVALID && !r->error[0]) r->error="Invalid argument or reader mode";
        if (code==XSM_BUFFER) r->error="Output buffer too small";
        return code;
    } catch (const std::runtime_error&) {
        r->error="Unable to read EVO log";
        return XSM_IO;
    } catch (...) {
        r->error="Snapshot processing failed";
        return XSM_INTERNAL;
    }
}
}
extern "C" {
uint32_t xsm_abi_version(void) {return 1;}
xsm_reader* xsm_create(int mode,const char* path) {
    try {
        if (mode!=XSM_LIVE && mode!=XSM_MANUAL) return nullptr;
        if (mode==XSM_MANUAL && path) return nullptr;
        auto r=std::make_unique<xsm_reader>();
        r->live=mode==XSM_LIVE;
        if (path && *path) r->preferred=fs::absolute(fs::path(reinterpret_cast<const char8_t*>(path)));
        else if (r->live) r->folder=saved_logs();
        return r.release();
    } catch (...) { return nullptr; }
}
void xsm_destroy(xsm_reader* r) {delete r;}
const char* xsm_last_error(const xsm_reader* r) {return r?r->error:"Null reader";}
int xsm_reset(xsm_reader* r) {
    return guard(r,[&]{r->reset(); return XSM_OK;});
}
int xsm_poll(xsm_reader* r) {
    return guard(r,[&]() -> int {
        if (!r->live) return XSM_INVALID;
        r->cache.clear();
        int code=r->poll([](auto name,auto& dst){return mapping(name,dst);});
        return r->error[0]?XSM_INVALID:code;
    });
}
int xsm_feed_log(xsm_reader* r,const void* data,size_t n) {
    return guard(r,[&]{
        if (r->live || (!data && n)) return XSM_INVALID;
        r->cache.clear();
        if (n) r->state.feed({static_cast<const char*>(data),n});
        return XSM_OK;
    });
}
int xsm_feed_season(xsm_reader* r,const void* data,size_t n) {
    return guard(r,[&]{
        if (r->live || !data || !n) return XSM_INVALID;
        r->cache.clear();
        if (n>evo::season_limit) { r->error=season_error; return XSM_INVALID; }
        if (r->state.native.attach_season(r->state.race,{static_cast<const char*>(data),n})) return XSM_OK;
        r->error="Invalid or unmatched season";
        return XSM_INVALID;
    });
}
int xsm_feed_results(xsm_reader* r,const void* data,size_t n) {
    return guard(r,[&]{
        if (r->live || !data || !n) return XSM_INVALID;
        r->cache.clear();
        if (n>evo::results_limit) { r->error=results_error; return XSM_INVALID; }
        if (r->state.native.attach_results(r->state.race,{static_cast<const char*>(data),n})) return XSM_OK;
        r->error="Invalid or unmatched results";
        return XSM_INVALID;
    });
}
int xsm_feed_memory(xsm_reader* r,uint64_t t,const void* g,size_t gn,
                    const void* p,size_t pn,const void* s,size_t sn) {
    return guard(r,[&]{
        if (r->live || !g || gn<4900 || (p?pn<800:pn!=0) || (s?sn<208:sn!=0))
            return XSM_INVALID;
        r->cache.clear();
        r->state.update(t,g,p,s);
        return XSM_OK;
    });
}
int xsm_snapshot_json(xsm_reader* r,char* dst,size_t cap,size_t* required) {
    return guard(r,[&]{
        if (!required || (!dst && cap)) return XSM_INVALID;
        if (r->cache.empty()) r->cache=r->state.snapshot(r->live).dump(
            -1,' ',false,evo::Json::error_handler_t::replace);
        *required=r->cache.size()+1;
        if (cap<*required) return XSM_BUFFER;
        std::memcpy(dst,r->cache.c_str(),*required);
        return XSM_OK;
    });
}
}
