#pragma once

#include <algorithm>
#include <vector>

namespace board {

struct Rect { int x, y, w, h; };

namespace layout {

constexpr int cellW = 76, cellH = 78, padW = 16, padH = 46;
constexpr int minW = 2 * cellW + padW, minH = cellH + padH;

// Allocate rows within one column. Reserve a full row for every section, then
// spend each extra row where it removes the most scrolling. Limit the weight
// of huge directories so a single section cannot monopolize the desktop.
struct Column {
    int cost;
    std::vector<int> rows;
};

inline Column column(const std::vector<int>& counts, int begin, int end,
                     int cells, int rowBudget) {
    Column result{36 + 12 * cells, std::vector<int>(end - begin, 1)};
    auto loss = [&](int i, int rows) {
        const int n = std::clamp(counts[begin + i], 0, 128);
        const int missing = n - rows * cells;
        if (missing <= 0) return -missing;
        return 24 + 8 * missing + 256 * missing * missing / (n * n);
    };
    for (int total = end - begin; total < rowBudget; ++total) {
        int pick = -1, gain = 0;
        for (int i = 0; i < end - begin; ++i) {
            int r = result.rows[i];
            int d = loss(i, r) - loss(i, r + 1);
            if (d > gain) { pick = i; gain = d; }
        }
        if (pick < 0) break;
        ++result.rows[pick];
    }
    for (int i = 0; i < end - begin; ++i) {
        int r = result.rows[i];
        result.cost += loss(i, r);
        if (r > cells * 2) result.cost += (r - cells * 2) * 3;
    }
    return result;
}

// Used only when even tightly packed 168 x 124 rectangles do not fit.
inline std::vector<Rect> tiny(int W, int H, int n) {
    int cols = 1;
    double best = 0;
    for (int c = 1; c <= n; ++c) {
        int r = (n + c - 1) / c;
        double scale = (std::min)((W / c) / double(minW), (H / r) / double(minH));
        if (scale > best) { best = scale; cols = c; }
    }
    int rows = (n + cols - 1) / cols;
    int w = (std::min)(minW, W / cols), h = (std::min)(minH, H / rows);
    std::vector<Rect> out;
    if (w <= 0 || h <= 0) return out;
    for (int i = 0; i < n; ++i)
        out.push_back({W - (cols - i / rows) * w, (i % rows) * h, w, h});
    return out;
}

} // namespace layout

// All dimensions are in logical pixels. Output order equals input order.
// Columns run top to bottom, then left to right, anchored at the upper right.
inline std::vector<Rect> arrange(int W, int H, const std::vector<int>& counts) {
    using namespace layout;
    const int n = int(counts.size());
    if (W <= 0 || H <= 0 || n == 0) return {};
    int margin = 12, gap = 12, required = 0;
    for (;;) {
        int stack = (H - 2 * margin + gap) / (minH + gap);
        if (stack > 0) {
            int cols = (n + stack - 1) / stack;
            required = cols * (minW + gap) - gap;
            if (required <= W - 2 * margin) break;
        }
        if (margin == 0) return tiny(W, H, n);
        margin -= 4;
        gap = (std::min)(gap, margin);
    }
    const int usableH = H - 2 * margin;
    // Keep at least the left third clear when feasible. Column widths and gaps
    // are multiples of four. Count the trailing gap to simplify the recurrence.
    constexpr int unit = 4;
    const int budget = (std::min)(n * (10 * cellW + padW + gap),
        (std::max)(required, (std::min)(W - 2 * margin, W - W / 3 - margin)) + gap) / unit;
    constexpr int inf = 100000000;
    struct State { int cost = inf, begin = -1, cells = 0; };
    std::vector<std::vector<State>> dp(n + 1, std::vector<State>(budget + 1));
    dp[0][0].cost = 0;
    // For every prefix of the ordered groups, retain the best arrangement
    // of each possible width. All sections in a column share its two edges.
    for (int start = 0; start < n; ++start) {
        for (int end = start + 1; end <= n; ++end) {
            int rows = (usableH + gap - (end - start) * (padH + gap)) / cellH;
            if (rows < end - start) break;
            for (int c = 2; c <= 10; ++c) {
                int width = (c * cellW + padW + gap) / unit;
                if (width > budget) break;
                auto col = column(counts, start, end, c, rows);
                for (int x = 0; x + width <= budget; ++x) {
                    if (dp[start][x].cost == inf) continue;
                    auto& next = dp[end][x + width];
                    int cost = dp[start][x].cost + col.cost;
                    if (cost < next.cost) next = {cost, start, c};
                }
            }
        }
    }
    int used = 0;
    for (int x = 1; x <= budget; ++x)
        if (dp[n][x].cost < dp[n][used].cost) used = x;
    if (!used) return tiny(W, H, n);
    std::vector<Rect> out(n);
    int right = W - margin;
    for (int end = n; end > 0;) {
        auto s = dp[end][used];
        int width = s.cells * cellW + padW;
        int rows = (usableH + gap - (end - s.begin) * (padH + gap)) / cellH;
        auto col = column(counts, s.begin, end, s.cells, rows);
        int y = margin;
        for (int i = s.begin; i < end; ++i) {
            int height = col.rows[i - s.begin] * cellH + padH;
            out[i] = {right - width, y, width, height};
            y += height + gap;
        }
        right -= width + gap;
        used -= (width + gap) / unit;
        end = s.begin;
    }
    return out;
}

} // namespace board
