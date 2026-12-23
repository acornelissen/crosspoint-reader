#pragma once

#include <HalStorage.h>
#include <Logging.h>

#include <cstddef>
#include <cstdint>
#include <string>

namespace ProgressFile {

// Writes `len` bytes of reader progress to `<cachePath>/progress.bin` without
// ever leaving the canonical file half-written.
//
// The bytes go to a temporary `progress.bin.tmp` first; only once that is fully
// written and closed is it renamed over progress.bin. An interrupted write
// (power loss or a crash mid-SPI) therefore damages only the throwaway temp file.
// Previously a truncate-in-place write that was cut short left progress.bin with
// a broken FAT cluster chain that the firmware could neither rewrite nor clear,
// stranding the book on an old page (issue #2275).
//
// The replace is Storage.replaceFile, which moves the old file aside to
// progress.bin.bak first. A crash between its two renames leaves the .bak and no
// progress.bin; openForRead falls back to the .bak, so at worst the previous
// position loads.
//
// Note: this prevents corruption on a healthy card going forward. It cannot
// repair an already-corrupted progress.bin -- removing the stale file may itself
// fail at the FAT level, in which case recovery still requires fsck on a host.
//
// Returns true only if the new progress.bin is fully in place.
inline bool writeAtomic(const std::string& cachePath, const uint8_t* data, size_t len) {
  const std::string finalPath = cachePath + "/progress.bin";
  const std::string tmpPath = cachePath + "/progress.bin.tmp";

  {
    HalFile f;
    if (!Storage.openFileForWrite("PRG", tmpPath, f)) {
      LOG_ERR("PRG", "Could not open temp progress file for write: %s", tmpPath.c_str());
      return false;
    }
    const size_t written = f.write(data, len);
    if (written != len) {
      LOG_ERR("PRG", "Short write saving progress to %s: %u/%u bytes", tmpPath.c_str(), (unsigned)written,
              (unsigned)len);
      return false;
    }
    // Close here and check it: a failed close must not replace good progress
    // with a short temp. The file must also be closed before it is renamed.
    if (!f.close()) {
      LOG_ERR("PRG", "Close failed saving progress to %s", tmpPath.c_str());
      Storage.remove(tmpPath.c_str());
      return false;
    }
  }

  if (!Storage.replaceFile(tmpPath.c_str(), finalPath.c_str())) {
    LOG_ERR("PRG", "Failed to replace progress file: %s", finalPath.c_str());
    Storage.remove(tmpPath.c_str());
    return false;
  }
  return true;
}

// Opens `path` for reading; when it is missing, opens `path.bak`, which a save
// cut short inside replaceFile leaves behind. Nothing is deleted: the next save
// restores or cleans the .bak itself.
inline bool openForRead(const char* moduleName, const std::string& path, HalFile& file) {
  if (Storage.openFileForRead(moduleName, path, file)) return true;
  if (Storage.exists(path.c_str())) return false;
  return Storage.openFileForRead(moduleName, path + ".bak", file);
}

}  // namespace ProgressFile
