// EVO-XSM by EWSimRacing LLC. See LICENSE and ATTRIBUTION.md in the SDK.
// SPDX-License-Identifier: LicenseRef-EVO-XSM-Attribution-1.0
#include "evo_xsm.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <thread>
#include <chrono>
#include <vector>

// Usage: xsm_example.exe [path-to-saved-EVO-log.txt]
int main(int argc, char** argv) {
    if (xsm_abi_version()!=1) return 1;
    if (argc==2 && std::strcmp(argv[1],"--version")==0) {
        std::puts("EVO-XSM " XSM_VERSION " ABI 1"); return 0;
    }
    std::unique_ptr<xsm_reader,decltype(&xsm_destroy)> r(
        xsm_create(argc>1?XSM_MANUAL:XSM_LIVE,nullptr),xsm_destroy);
    if (!r) return 1;
    if (argc>1) {
        FILE* file=nullptr;
        if (fopen_s(&file,argv[1],"rb")) return 2;
        char buffer[65536];
        while (auto n=std::fread(buffer,1,sizeof buffer,file)) {
            if (xsm_feed_log(r.get(),buffer,n)!=XSM_OK) {std::fclose(file); return 3;}
        }
        int failed=std::ferror(file);
        std::fclose(file);
        if (failed) return 3;
    } else {
        int code=xsm_poll(r.get());
        if (code==XSM_WAITING) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            code=xsm_poll(r.get());
        }
        if (code<0) {std::fprintf(stderr,"%s\n",xsm_last_error(r.get())); return 4;}
        if (code==XSM_WAITING) std::fprintf(stderr,"Waiting for live EVO telemetry.\n");
    }
    size_t n=0;
    if (xsm_snapshot_json(r.get(),nullptr,0,&n)!=XSM_BUFFER) return 5;
    std::vector<char> json(n);
    if (xsm_snapshot_json(r.get(),json.data(),n,&n)!=XSM_OK) return 6;
    std::puts(json.data());
}
