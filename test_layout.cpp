#include "src/boardlayout.h"
#include <climits>
#include <cstdio>
#include <cstdlib>

using std::vector;
static int checks = 0;

static void test(int W, int H, const vector<int>& counts, bool show = false) {
    const int n = int(counts.size());
    const auto boxes = board::arrange(W, H, counts);
    auto require = [&](bool ok, const char* reason) {
        if (!ok) {
            std::fprintf(stderr, "FAIL: %dx%d, %d groups: %s\n", W, H, n, reason);
            std::exit(1);
        }
    };
    require(int(boxes.size()) == n, "missing a section");
    const bool regular = ((W - 12) / 180) * ((H - 12) / 136) >= n;
    const bool fullSize = (W / 168) * (H / 124) >= n;
    const bool wallpaper = ((W - W / 3) / 180) * ((H - 12) / 136) >= n;
    const int gap = regular ? 12 : 0;
    int visible = 0;
    if (show) std::printf("%dx%d", W, H);
    for (int i = 0; i < n; ++i) {
        auto b = boxes[i];
        require(b.w > 0 && b.h > 0 && b.x >= gap && b.y >= gap &&
                b.x + b.w <= W - gap && b.y + b.h <= H - gap, "outside work area");
        if (fullSize) {
            require(b.w >= 168 && b.h >= 124, "minimum size");
            require((b.w - 16) % 76 == 0 && (b.h - 46) % 78 == 0, "partial cell");
        }
        if (wallpaper) require(b.x >= W / 3, "uses left third without need");
        if (i > 0) {
            auto prev = boxes[i - 1];
            require(b.x > prev.x || (b.x == prev.x && b.y > prev.y && b.w == prev.w),
                    "group order or column alignment");
        }
        for (int j = 0; j < i; ++j) {
            auto a = boxes[j];
            require(a.x + a.w + gap <= b.x || b.x + b.w + gap <= a.x ||
                    a.y + a.h + gap <= b.y || b.y + b.h + gap <= a.y, "overlap or spacing");
        }
        const int cap = ((b.w - 16) / 76) * ((b.h - 46) / 78);
        visible += std::min(std::max(counts[i], 0), cap);
        if (show) std::printf(" [%d,%d %dx%d]", b.x, b.y, b.w, b.h);
    }
    if (regular) {
        require(boxes.front().y == 12, "top alignment");
        require(boxes.back().x + boxes.back().w == W - 12, "right alignment");
    }
    if (show) {
        std::printf(" visible %d/80\n", visible);
        if (W >= 1536 && H >= 816) require(visible == 80, "unnecessary scrolling");
        if (W == 1920) require(boxes.front().x >= W / 2, "left half should be clear");
    }
    ++checks;
}

int main() {
    struct Size { int w, h; };
    const Size screens[] = {
        {640, 480}, {800, 600}, {1024, 768}, {1280, 672}, {1280, 720}, {1366, 720},
        {1440, 860}, {1536, 816}, {1600, 900}, {1920, 1032}, {2560, 1392},
        {3440, 1392}, {3840, 2112}, {720, 1200}, {1080, 1872}
    };
    for (auto s : screens) {
        test(s.w, s.h, {4, 12, 12, 24, 28}, true);
        for (int n = 5; n <= 10; ++n) {
            test(s.w, s.h, vector<int>(n, 0));
            test(s.w, s.h, vector<int>(n, 5));
            test(s.w, s.h, vector<int>(n, INT_MAX));
            vector<int> mix{4, 12, 12, 24, 28, 0, 2, 3, 188, -1};
            mix.resize(n);
            test(s.w, s.h, mix);
        }
    }
    test(336, 620, vector<int>(10, 20)); // exact fit without margins
    test(320, 400, vector<int>(10, 20)); // physically impossible at minimum size
    if (!board::arrange(1920, 1032, {}).empty() ||
        !board::arrange(0, 1000, {4, 5}).empty() ||
        !board::arrange(1200, -1, {4, 5}).empty()) return 1;
    std::printf("PASS %d layouts and 3 empty/invalid inputs\n", checks);
}
