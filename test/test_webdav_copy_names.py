"""Compile WebDAV COPY's name check; run with python3 test/test_webdav_copy_names.py."""

from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/network/WebDAVHandler.cpp").read_text()
helper = source[source.index("bool sameFatPath(const String& a, const String& b)"):source.index("}  // namespace")]

harness = r"""
#include <cassert>
#include <string>
#include <strings.h>
// The part of Arduino's String the helper uses.
class String {
 public:
  String(const char* s) : s_(s) {}
  unsigned int length() const { return s_.size(); }
  char operator[](unsigned int i) const { return s_[i]; }
  const char* c_str() const { return s_.c_str(); }
  String operator+(const char* t) const { return String((s_ + t).c_str()); }

 private:
  std::string s_;
};
""" + helper + r"""
// A COPY source that is the destination's temp or .bak is refused.
bool refused(const String& src, const String& dst) {
  return sameFatPath(src, dst + ".davtmp") || sameFatPath(src, dst + ".bak");
}
int main() {
  assert(refused("/a.epub.davtmp", "/a.epub"));
  assert(refused("/a.epub.bak", "/a.epub"));
  // FAT opens these as the same files.
  assert(refused("/A.EPUB.DAVTMP", "/a.epub"));
  assert(refused("/a.epub.davtmp. ", "/a.epub"));
  assert(refused("/books/a.epub.BAK", "/books/a.epub"));
  // Ordinary copies, and working files of another destination, go ahead.
  assert(!refused("/a.epub", "/b.epub"));
  assert(!refused("/a.epub.davtmp", "/b.epub"));
  assert(!refused("/a.epub.bak", "/a.epub.bak2"));
  assert(!refused("/books/a.epub.davtmp", "/a.epub"));
}
"""

with tempfile.TemporaryDirectory() as directory:
    tmp = Path(directory)
    (tmp / "names.cpp").write_text(harness)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror", str(tmp / "names.cpp"), "-o",
                    str(tmp / "names")], check=True)
    subprocess.run([str(tmp / "names")], check=True)
print("Passed: WebDAV COPY refuses its destination's working files as a source")
