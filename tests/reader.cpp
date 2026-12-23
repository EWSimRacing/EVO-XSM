// Exercise the private polling path with a fake page source, without exporting test hooks.
#include "../src/api.cpp"
#include <stdexcept>

void require(bool ok) {
    if (!ok) throw std::logic_error("Unexpected reader state");
}

template<size_t N>
void stability() {
    std::array<char,N> dst{};
    int copies=0;
    auto changing=[&](auto& bytes) {
        bytes.fill(0);
        bytes.back()=char(++copies);
    };
    require(evo::stable_page(dst,changing)==Page::busy && copies==6 && dst.back()==0);
    copies=0;
    require(evo::stable_page(dst,[&](auto& bytes){
        bytes.fill(0);
        bytes.front()=char(++copies<3?copies:3);
    })==Page::ready && copies==4 && dst.front()==3);
}

int wmain(int argc, wchar_t** argv) {
    stability<4900>();
    stability<800>();
    stability<208>();
    xsm_reader reader;
    int seq=1, status=2;
    size_t busy=0;
    auto read=[&](const wchar_t*,auto& bytes) {
        if (bytes.size()==busy) return Page::busy;
        if (bytes.size()!=4900) return Page::missing;
        bytes.fill(0);
        std::memcpy(bytes.data(),&seq,4);
        std::memcpy(bytes.data()+4,&status,4);
        return Page::ready;
    };
    require(reader.poll(read)==XSM_WAITING);
    ++seq;
    require(reader.poll(read)==XSM_OK);
    auto stamp=reader.state.memory.stamp;
    ++seq;
    for (size_t size:{4900,800,208}) {
        busy=size;
        require(reader.poll(read)==XSM_WAITING);
        require(reader.packet==2 && reader.has_packet && reader.state.memory.stamp==stamp);
    }
    busy=0;
    require(reader.poll(read)==XSM_OK && reader.packet==3);
    status=0;
    require(reader.poll(read)==XSM_WAITING && !reader.has_packet);
    if (argc==2) {
        // The Python fixture supplies a private log, season and results directory.
        reader.preferred=argv[1];
        reader.tail(1);
        require(reader.offset==4*1024*1024 && !reader.state.native.end);
        reader.tail(2);
        require(reader.state.native.end!=0);
        reader.files(2);
        require(reader.error==season_error);
        reader.error="";
        reader.files(1002);
        require(reader.error==results_error);
        reader.error="";
        reader.files(2002);
        require(!reader.error[0] && reader.state.native.results.empty());
        reader.reset();
        reader.tail(3002);
        reader.tail(3003);
        reader.files(3003);
        require(reader.error==season_error);
    }
}
