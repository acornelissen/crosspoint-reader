#pragma once
// An SD card in memory. replaceFile follows SDCardManager::replaceFile in the
// FreeInk SDK, without its rollbacks: final -> final.bak,
// tmp -> final, remove final.bak. A reset can be injected after any rename.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>

struct FakeCard {
  std::map<std::string, std::string> files;
  bool failClose = false;
  int renamesUntilReset = -1;  // renames left before the power goes; -1 for never
  bool reset = false;          // set when the injected reset hit; later renames fail
};
inline FakeCard card;

class HalFile {
 public:
  bool openRead(const std::string& path) {
    if (!card.files.count(path)) return false;
    path_ = path;
    pos_ = 0;
    return true;
  }
  void openWrite(const std::string& path) {
    path_ = path;
    card.files[path].clear();
  }
  int read(void* buffer, const size_t count) {
    const std::string& data = card.files[path_];
    const size_t n = std::min(count, data.size() - pos_);
    std::memcpy(buffer, data.data() + pos_, n);
    pos_ += n;
    return static_cast<int>(n);
  }
  size_t write(const uint8_t* buffer, size_t count) {
    card.files[path_].append(reinterpret_cast<const char*>(buffer), count);
    return count;
  }
  bool close() { return !card.failClose; }
  void flush() {}

 private:
  std::string path_;
  size_t pos_ = 0;
};

class HalStorage {
 public:
  static HalStorage& getInstance() {
    static HalStorage instance;
    return instance;
  }
  bool openFileForRead(const char*, const std::string& path, HalFile& file) { return file.openRead(path); }
  bool openFileForWrite(const char*, const std::string& path, HalFile& file) {
    file.openWrite(path);
    return true;
  }
  bool remove(const char* path) { return card.files.erase(path) == 1; }
  bool exists(const char* path) { return card.files.count(path) == 1; }
  // SdFat will not replace an existing destination.
  bool rename(const char* from, const char* to) {
    if (card.reset) return false;
    if (card.renamesUntilReset == 0) {
      card.reset = true;
      return false;
    }
    if (card.renamesUntilReset > 0) --card.renamesUntilReset;
    const auto it = card.files.find(from);
    if (it == card.files.end() || card.files.count(to)) return false;
    card.files[to] = it->second;
    card.files.erase(it);
    return true;
  }
  bool replaceFile(const char* tmp, const char* path) {
    const std::string bak = std::string(path) + ".bak";
    if (exists(bak.c_str())) {
      if (exists(path)) remove(path);
      if (!rename(bak.c_str(), path)) return false;
    }
    const bool previous = exists(path);
    if (previous && !rename(path, bak.c_str())) return false;
    if (!rename(tmp, path)) return false;
    if (previous) remove(bak.c_str());
    return true;
  }
};

#define Storage HalStorage::getInstance()
