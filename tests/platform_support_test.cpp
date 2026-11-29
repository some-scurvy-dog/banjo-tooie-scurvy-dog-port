#include "platform_support.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#include <atomic>
#include <thread>
#endif

namespace {
void require(bool ok,const char* message) { if (!ok) throw std::runtime_error(message); }
template<class F> void rejects(F call) {
    bool rejected=false;
    try { call(); } catch(const std::exception&) { rejected=true; }
    require(rejected,"Invalid operation unexpectedly succeeded");
}
}
int main(int argc,char** argv) {
    try {
        if (argc!=2) throw std::runtime_error("Requires a test output directory");
        namespace platform=tooie::platform;
        require(platform::digest({},false)=="da39a3ee5e6b4b0d3255bfef95601890afd80709","Empty SHA1 mismatch");
        require(platform::digest({},true)=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855","Empty SHA256 mismatch");
        const std::vector<uint8_t> abc={'a','b','c'};
        require(platform::digest(abc,false)=="a9993e364706816aba3e25717850c26c9cd0d89d","abc SHA1 mismatch");
        require(platform::digest(abc,true)=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","abc SHA256 mismatch");
        // FIPS 180 one-million-'a' vectors; Windows uses the one-shot span path.
        const std::vector<uint8_t> million(1000000,'a');
        const std::string million_sha1="34aa973cd4c4daa4f61eeb2bdbad27316534016f";
        const std::string million_sha256="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0";
        require(platform::digest(million,false)==million_sha1,"Million-a SHA1 mismatch");
        require(platform::digest(million,true)==million_sha256,"Million-a SHA256 mismatch");
#ifdef _WIN32
        // Alternate algorithms concurrently; only immutable pseudo-handles are shared.
        std::atomic_bool mismatch{false};
        std::vector<std::thread> workers;
        for (int t=0;t<4;++t) workers.emplace_back([&] {
            for (int i=0;i<16;++i)
                if (platform::digest(million,i&1)!=((i&1)?million_sha256:million_sha1)) mismatch=true;
        });
        for (auto& worker:workers) worker.join();
        require(!mismatch,"Concurrent SHA1/SHA256 mismatch");
#endif
        std::filesystem::path directory=argv[1];
        std::filesystem::create_directories(directory);
        std::vector<uint8_t> content(3*65536+17);
        for(std::size_t i=0;i<content.size();++i) content[i]=static_cast<uint8_t>(i*37+11);
        auto file_path=directory/"streaming-hash.bin";
        { std::ofstream file(file_path,std::ios::binary); file.write(reinterpret_cast<const char*>(content.data()),content.size()); require(bool(file),"Fixture write failed"); }
        require(platform::file_sha256(file_path)==platform::digest(content,true),"Streaming file SHA256 mismatch");
        rejects([&]{platform::file_sha256(directory/"missing-input.bin");});
        auto executable=platform::executable_path();
        require(executable.is_absolute() && std::filesystem::is_regular_file(executable),"Executable path is not a real absolute file");
        require(platform::file_sha256(executable).size()==64,"Executable file could not be hashed");
        std::cout<<"PASS platform support: SHA1/SHA256 vectors, streaming files, executable identity\n";
        return 0;
    } catch(const std::exception& error) { std::cerr<<"FAIL "<<error.what()<<'\n';return 1; }
}
