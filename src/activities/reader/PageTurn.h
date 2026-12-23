#pragma once

namespace page_turn {

// Whether a forward turn from `page` (0-based) stays in the chapter. While the section is paginating or
// holds a partial cache, its page count is a watermark: the next page exists, and the render builds on to it.
constexpr bool forwardStaysInSection(const int page, const int pageCount, const bool morePagesFollow) {
  return page < pageCount - 1 || morePagesFollow;
}

// `page` clamped into a laid-out chapter of `pageCount` pages. An empty chapter is at page 0.
constexpr int clampToSection(const int page, const int pageCount) {
  return pageCount <= 0 || page < 0 ? 0 : (page >= pageCount ? pageCount - 1 : page);
}

}  // namespace page_turn
