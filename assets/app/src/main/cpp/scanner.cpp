#include <jni.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

static std::vector<uint8_t> parsePattern(const std::string& p) {
    std::vector<uint8_t> out;
    std::istringstream ss(p);
    std::string tok;
    while (ss >> tok) {
        if (tok == "??") out.push_back(0xFF);
        else out.push_back((uint8_t)std::stoul(tok, nullptr, 16));
    }
    return out;
}

static bool match(const uint8_t* mem, const std::vector<uint8_t>& pat) {
    for (size_t i = 0; i < pat.size(); ++i) {
        if (pat[i] != 0xFF && mem[i] != pat[i]) return false;
    }
    return true;
}

// Найти базовый адрес и размер r-xp сегмента libUE4.so
static bool findLibRange(int pid, const char* lib, uintptr_t& base, uintptr_t& end) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/maps", pid);
    std::ifstream maps(path);
    std::string line;
    while (std::getline(maps, line)) {
        if (line.find(lib) == std::string::npos) continue;
        if (line.find("r-xp") == std::string::npos) continue;
        unsigned long s, e;
        sscanf(line.c_str(), "%lx-%lx", &s, &e);
        base = s; end = e;
        return true;
    }
    return false;
}

// Сканировать по паттерну и вернуть список адресов
static std::vector<uintptr_t> scan(int pid, uintptr_t base, uintptr_t end,
                                   const std::vector<uint8_t>& pat) {
    std::vector<uintptr_t> hits;
    char memPath[64];
    snprintf(memPath, sizeof(memPath), "/proc/%d/mem", pid);
    int fd = open(memPath, O_RDONLY);
    if (fd < 0) return hits;

    const size_t CHUNK = 1 << 20; // 1 МБ
    std::vector<uint8_t> buf(CHUNK);

    for (uintptr_t addr = base; addr < end; addr += CHUNK) {
        size_t toRead = (end - addr < CHUNK) ? (size_t)(end - addr) : CHUNK;
        ssize_t n = pread(fd, buf.data(), toRead, addr);
        if (n <= 0) continue;

        for (size_t i = 0; i + pat.size() <= (size_t)n; ++i) {
            if (match(buf.data() + i, pat)) {
                hits.push_back(addr + i);
                if (hits.size() >= 8) break; // защита от сотен совпадений
            }
        }
    }
    close(fd);
    return hits;
}

extern "C" JNIEXPORT jlongArray JNICALL
Java_com_example_pubgdumper_Scanner_nativeScan(
        JNIEnv* env, jclass, jint pid, jstring libName, jstring pattern) {

    const char* lib = env->GetStringUTFChars(libName, nullptr);
    const char* patStr = env->GetStringUTFChars(pattern, nullptr);
    std::vector<uint8_t> pat = parsePattern(patStr);

    uintptr_t base = 0, end = 0;
    std::vector<uintptr_t> hits;
    if (findLibRange(pid, lib, base, end)) {
        hits = scan(pid, base, end, pat);
    }

    env->ReleaseStringUTFChars(libName, lib);
    env->ReleaseStringUTFChars(pattern, patStr);

    jlongArray arr = env->NewLongArray((jsize)hits.size());
    std::vector<jlong> tmp(hits.begin(), hits.end());
    env->SetLongArrayRegion(arr, 0, (jsize)tmp.size(), tmp.data());
    return arr;
}

extern "C" JNIEXPORT jlong JNICALL
Java_com_example_pubgdumper_Scanner_nativeGetBase(
        JNIEnv* env, jclass, jint pid, jstring libName) {
    const char* lib = env->GetStringUTFChars(libName, nullptr);
    uintptr_t base = 0, end = 0;
    findLibRange(pid, lib, base, end);
    env->ReleaseStringUTFChars(libName, lib);
    return (jlong)base;
}
