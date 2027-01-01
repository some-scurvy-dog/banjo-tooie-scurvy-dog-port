#include "platform_support.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <sstream>
#include <limits>
#include <stdexcept>
#include <system_error>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <bcrypt.h>
#elif defined(__APPLE__)
#include <cerrno>
#include <mach-o/dyld.h>
#include <openssl/evp.h>
#include <unistd.h>
#else
#include <cerrno>
#include <openssl/evp.h>
#include <unistd.h>
#endif

namespace {
std::string hexadecimal(std::span<const uint8_t> bytes) {
    constexpr char digits[]="0123456789abcdef";
    std::string result(bytes.size()*2,'0');
    for (std::size_t i=0;i<bytes.size();++i) {
        result[i*2]=digits[bytes[i]>>4];
        result[i*2+1]=digits[bytes[i]&15];
    }
    return result;
}
#ifdef _WIN32
void crypto_check(NTSTATUS result,const char* action) {
    if (result<0) throw std::runtime_error(std::string(action)+" failed (NTSTATUS "+std::to_string(static_cast<uint32_t>(result))+")");
}
struct Algorithm {
    BCRYPT_ALG_HANDLE value=nullptr;
    explicit Algorithm(bool sha256) {
        crypto_check(BCryptOpenAlgorithmProvider(&value,sha256?BCRYPT_SHA256_ALGORITHM:BCRYPT_SHA1_ALGORITHM,nullptr,0),"BCryptOpenAlgorithmProvider");
    }
    ~Algorithm() { if(value) BCryptCloseAlgorithmProvider(value,0); }
    Algorithm(const Algorithm&)=delete;
    Algorithm& operator=(const Algorithm&)=delete;
};
struct Hasher {
    Algorithm algorithm;
    std::vector<uint8_t> object;
    BCRYPT_HASH_HANDLE handle=nullptr;
    ULONG output_size=0;
    explicit Hasher(bool sha256):algorithm(sha256) {
        ULONG object_size=0,received=0;
        crypto_check(BCryptGetProperty(algorithm.value,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&object_size),sizeof(object_size),&received,0),"BCryptGetProperty object length");
        if (received!=sizeof(object_size)) throw std::runtime_error("BCrypt object length has unexpected size");
        crypto_check(BCryptGetProperty(algorithm.value,BCRYPT_HASH_LENGTH,reinterpret_cast<PUCHAR>(&output_size),sizeof(output_size),&received,0),"BCryptGetProperty hash length");
        if (received!=sizeof(output_size) || output_size!=(sha256?32u:20u)) throw std::runtime_error("BCrypt digest length mismatch");
        object.resize(object_size);
        crypto_check(BCryptCreateHash(algorithm.value,&handle,object.data(),object_size,nullptr,0,0),"BCryptCreateHash");
    }
    ~Hasher() { if(handle) BCryptDestroyHash(handle); }
    Hasher(const Hasher&)=delete;
    Hasher& operator=(const Hasher&)=delete;
    void update(std::span<const uint8_t> bytes) {
        while (!bytes.empty()) {
            ULONG count=static_cast<ULONG>(std::min<std::size_t>(bytes.size(),std::numeric_limits<ULONG>::max()));
            crypto_check(BCryptHashData(handle,const_cast<PUCHAR>(bytes.data()),count,0),"BCryptHashData");
            bytes=bytes.subspan(count);
        }
    }
    std::string finish() {
        std::array<uint8_t,32> output{};
        crypto_check(BCryptFinishHash(handle,output.data(),output_size,0),"BCryptFinishHash");
        return hexadecimal(std::span(output).first(output_size));
    }
};
#else
struct Hasher {
    EVP_MD_CTX* context=nullptr;
    explicit Hasher(bool sha256):context(EVP_MD_CTX_new()) {
        if (!context) throw std::runtime_error("Digest allocation failed");
        if (EVP_DigestInit_ex(context,sha256?EVP_sha256():EVP_sha1(),nullptr)!=1) {
            EVP_MD_CTX_free(context);
            context=nullptr;
            throw std::runtime_error("Digest initialization failed");
        }
    }
    ~Hasher() { EVP_MD_CTX_free(context); }
    Hasher(const Hasher&)=delete;
    Hasher& operator=(const Hasher&)=delete;
    void update(std::span<const uint8_t> bytes) {
        if (!bytes.empty() && EVP_DigestUpdate(context,bytes.data(),bytes.size())!=1)
            throw std::runtime_error("Digest update failed");
    }
    std::string finish() {
        std::array<uint8_t,EVP_MAX_MD_SIZE> output{};
        unsigned int count=0;
        if (EVP_DigestFinal_ex(context,output.data(),&count)!=1) throw std::runtime_error("Digest finalization failed");
        return hexadecimal(std::span(output).first(count));
    }
};
#endif
}

namespace tooie::platform {
void relaunch(const std::filesystem::path& profile, const std::string& identity, bool managed_play) {
    const auto executable=executable_path();
#ifdef _WIN32
    // Both filenames are absolute and the profile has no trailing separator.
    const std::wstring token(identity.begin(), identity.end());
    const auto handoff = managed_play ? L"--return-managed-profile" : L"--return-profile";
    std::wstring command = L"\"" + executable.native() + L"\" " + handoff + L" \"" +
        profile.native() + L"\" " + token;
    STARTUPINFOW startup{}; startup.cb=sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable.c_str(),command.data(),nullptr,nullptr,FALSE,0,
            nullptr,nullptr,&startup,&process))
        throw std::system_error(GetLastError(),std::system_category(),"Could not return to launcher");
    CloseHandle(process.hThread); CloseHandle(process.hProcess);
#else
    execl(executable.c_str(), executable.c_str(), managed_play ? "--return-managed-profile" : "--return-profile",
        profile.c_str(), identity.c_str(), static_cast<char*>(nullptr));
    throw std::system_error(errno,std::generic_category(),"Could not return to launcher");
#endif
}
std::string digest(std::span<const uint8_t> bytes,bool sha256) {
#ifdef _WIN32
    // Windows 10+ one-shot hash on the immutable pseudo-handle; no provider is opened or closed.
    if (!bytes.empty() && bytes.size()<=std::numeric_limits<ULONG>::max()) {
        std::array<uint8_t,32> output{};
        const ULONG output_size=sha256?32u:20u;
        crypto_check(BCryptHash(sha256?BCRYPT_SHA256_ALG_HANDLE:BCRYPT_SHA1_ALG_HANDLE,nullptr,0,
            const_cast<PUCHAR>(bytes.data()),static_cast<ULONG>(bytes.size()),output.data(),output_size),"BCryptHash");
        return hexadecimal(std::span(output).first(output_size));
    }
#endif
    Hasher hash(sha256);
    hash.update(bytes);
    return hash.finish();
}
std::string file_sha256(const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open hash input: "+path.string());
    Hasher hash(true);
    std::array<uint8_t,65536> buffer{};
    while (file.read(reinterpret_cast<char*>(buffer.data()),buffer.size()) || file.gcount())
        hash.update(std::span(buffer).first(static_cast<std::size_t>(file.gcount())));
    if (!file.eof()) throw std::runtime_error("Cannot read hash input: "+path.string());
    return hash.finish();
}
std::filesystem::path executable_path() {
#ifdef _WIN32
    std::vector<wchar_t> path(1024);
    for (;;) {
        DWORD count=GetModuleFileNameW(nullptr,path.data(),static_cast<DWORD>(path.size()));
        if (!count) throw std::system_error(GetLastError(),std::system_category(),"GetModuleFileNameW");
        if (count<path.size()) return std::filesystem::path(std::wstring(path.data(),count));
        if (path.size()>=1024*1024) throw std::runtime_error("Executable path exceeds supported length");
        path.resize(path.size()*2);
    }
#elif defined(__APPLE__)
    uint32_t size=0;
    if (_NSGetExecutablePath(nullptr,&size)!=-1 || !size)
        throw std::runtime_error("_NSGetExecutablePath size query failed");
    std::vector<char> path(size);
    if (_NSGetExecutablePath(path.data(),&size)!=0)
        throw std::runtime_error("_NSGetExecutablePath failed");
    return std::filesystem::absolute(std::filesystem::path(path.data()));
#else
    std::vector<char> path(1024);
    for (;;) {
        ssize_t count=readlink("/proc/self/exe",path.data(),path.size());
        if (count<0) throw std::system_error(errno,std::generic_category(),"readlink executable");
        if (static_cast<std::size_t>(count)<path.size()) return std::filesystem::path(std::string(path.data(),count));
        if (path.size()>=1024*1024) throw std::runtime_error("Executable path exceeds supported length");
        path.resize(path.size()*2);
    }
#endif
}
}
