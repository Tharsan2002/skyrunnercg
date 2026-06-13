#pragma once
// ============================================================
//  MEMBER 2 — Filling & Visual Styling
//  filler.h
//  Handles: Scan-line polygon fill, Flood Fill (8-connected),
//           Boundary Fill, sprite/shape vertex definitions
// ============================================================
#include "renderer.h"
#include <vector>
#include <stack>
#include <algorithm>

// A 2D point used for polygon vertices
struct Point2D { int x, y; };

// Simple off-screen pixel buffer for flood/boundary fill
// 800x600 grid storing a packed RGB colour
static unsigned char pixelBuffer[WIN_W][WIN_H][3];

inline void pbSet(int x, int y, const Color& c) {
    if (x<0||x>=WIN_W||y<0||y>=WIN_H) return;
    pixelBuffer[x][y][0] = (unsigned char)(c.r*255);
    pixelBuffer[x][y][1] = (unsigned char)(c.g*255);
    pixelBuffer[x][y][2] = (unsigned char)(c.b*255);
    Renderer::myPutPixel(x, y, c);
}
inline bool pbMatch(int x, int y, const Color& c) {
    if (x<0||x>=WIN_W||y<0||y>=WIN_H) return false;
    return pixelBuffer[x][y][0]==(unsigned char)(c.r*255) &&
           pixelBuffer[x][y][1]==(unsigned char)(c.g*255) &&
           pixelBuffer[x][y][2]==(unsigned char)(c.b*255);
}

class Filler {
public:
    // ── 2a. Scan-line Polygon Fill ────────────────────────────
    // Renders solid convex/concave polygons (terrain, characters).
    // Processes scan lines from Ymin→Ymax, finds edge intersections,
    // sorts them, and fills horizontal spans between pairs.
    static void scanlineFill(const std::vector<Point2D>& poly, const Color& c) {
        if (poly.size() < 3) return;

        // Find vertical extent
        int ymin = poly[0].y, ymax = poly[0].y;
        for (auto& p : poly) {
            ymin = std::min(ymin, p.y);
            ymax = std::max(ymax, p.y);
        }

        int n = poly.size();
        for (int y = ymin; y <= ymax; y++) {
            std::vector<int> intersections;
            // Find all x intersections of scan line y with each edge
            for (int i = 0; i < n; i++) {
                Point2D a = poly[i];
                Point2D b = poly[(i+1) % n];

                if (a.y == b.y) continue; // skip horizontal edges

                // Ensure a is the lower point
                if (a.y > b.y) std::swap(a, b);

                // Odd-even rule: only count if y is strictly inside edge
                if (y < a.y || y >= b.y) continue;

                // x = x0 + (y - y0) * (x1 - x0) / (y1 - y0)
                int xi = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y);
                intersections.push_back(xi);
            }

            // Sort intersections left to right
            std::sort(intersections.begin(), intersections.end());

            // Fill spans between pairs (odd-even toggle)
            for (int i = 0; i+1 < (int)intersections.size(); i += 2) {
                Renderer::bresenhamLine(intersections[i], y,
                                        intersections[i+1], y, c);
            }
        }
    }

    // ── 2b. 8-connected Flood Fill ────────────────────────────
    // Starts at interior seed point, expands in 8 directions.
    // 8-connectivity prevents gaps at diagonal corners —
    // essential for irregular game shapes.
    static void floodFill8(int x, int y, const Color& fillColor,
                           const Color& oldColor) {
        if (!pbMatch(x, y, oldColor)) return;
        if (pbMatch(x, y, fillColor)) return;

        std::stack<std::pair<int,int>> stk;
        stk.push({x, y});

        // 8 directions: N NE E SE S SW W NW
        const int dx8[] = {0,1,1,1,0,-1,-1,-1};
        const int dy8[] = {1,1,0,-1,-1,-1,0,1};

        while (!stk.empty()) {
            std::pair<int,int> top = stk.top(); stk.pop();
            int cx = top.first, cy = top.second;
            if (!pbMatch(cx, cy, oldColor)) continue;
            pbSet(cx, cy, fillColor);
            for (int d = 0; d < 8; d++) {
                int nx = cx + dx8[d];
                int ny = cy + dy8[d];
                if (nx>=0 && nx<WIN_W && ny>=0 && ny<WIN_H)
                    if (pbMatch(nx, ny, oldColor))
                        stk.push({nx, ny});
            }
        }
    }

    // ── 2c. 8-connected Boundary Fill ─────────────────────────
    // Expands from seed point until it hits a specific border colour.
    // Used for UI elements (health bar fill, HUD boxes).
    static void boundaryFill8(int x, int y, const Color& fillColor,
                               const Color& borderColor) {
        if (pbMatch(x, y, borderColor)) return;
        if (pbMatch(x, y, fillColor))   return;

        std::stack<std::pair<int,int>> stk;
        stk.push({x, y});

        const int dx8[] = {0,1,1,1,0,-1,-1,-1};
        const int dy8[] = {1,1,0,-1,-1,-1,0,1};

        while (!stk.empty()) {
            std::pair<int,int> top = stk.top(); stk.pop();
            int cx = top.first, cy = top.second;
            if (pbMatch(cx, cy, borderColor)) continue;
            if (pbMatch(cx, cy, fillColor))   continue;
            pbSet(cx, cy, fillColor);
            for (int d = 0; d < 8; d++) {
                int nx = cx + dx8[d];
                int ny = cy + dy8[d];
                if (nx>=0 && nx<WIN_W && ny>=0 && ny<WIN_H)
                    stk.push({nx, ny});
            }
        }
    }

    // ── 2d. Solid rectangle fill (fast helper) ────────────────
    static void fillRect(int x, int y, int w, int h, const Color& c) {
        for (int row = y; row <= y+h; row++)
            Renderer::bresenhamLine(x, row, x+w, row, c);
    }

    // ── 2e. Draw player sprite (polygon-based) ────────────────
    // The player is defined as a set of polygons so scanline fill
    // can be demonstrated for the body, legs, arms.
    static void drawPlayer(int px, int py, bool facingRight,
                           bool isSquashed, bool isStretched,
                           float squashAmount = 1.0f) {
        float scaleY = 1.0f;
        float scaleX = 1.0f;
        // Pillar 1: smooth interpolated squash (1.3w, 0.7h → 1.0, 1.0)
        if (isSquashed) {
            scaleX = 1.0f + 0.3f * squashAmount;   // up to 1.3
            scaleY = 1.0f - 0.3f * squashAmount;    // down to 0.7
        }
        if (isStretched) { scaleX = 0.8f; scaleY = 1.4f; }

        int bh = (int)(40 * scaleY); // body height
        int bw = (int)(24 * scaleX); // body width (squash widens)
        if (bw < 16) bw = 16;        // minimum width

        // Body (solid blue rectangle via scanline)
        std::vector<Point2D> body = {
            {px - bw/2, py},
            {px + bw/2, py},
            {px + bw/2, py + bh},
            {px - bw/2, py + bh}
        };
        scanlineFill(body, BLUE);

        // Head (filled circle)
        int headR = 10;
        int headCY = py + bh + headR + 2;
        if (!facingRight) {
            // flip: just mirror head x
        }
        Renderer::filledCircle(px, headCY, headR, PINK);

        // Eyes (two small circles)
        int eyeOff = facingRight ? 3 : -3;
        Renderer::filledCircle(px + eyeOff, headCY + 2, 2, BLACK);

        // Legs (two small rectangles)
        fillRect(px - bw/2,       py - 14, 10, 14, BROWN);
        fillRect(px + bw/2 - 10,  py - 14, 10, 14, BROWN);

        // Outline the body
        Renderer::drawRect(px - bw/2, py, bw, bh, DARKGRAY);
    }

    // ── 2f. Draw a coin (circle + inner detail) ───────────────
    static void drawCoin(int cx, int cy, int r) {
        Renderer::filledCircle(cx, cy, r, GOLD);
        Renderer::midpointCircle(cx, cy, r, ORANGE);
        // Inner star hint
        Renderer::bresenhamLine(cx, cy-r+3, cx, cy+r-3, ORANGE);
        Renderer::bresenhamLine(cx-r+3, cy, cx+r-3, cy, ORANGE);
    }

    // ── 2g. Draw an enemy (pentagon body) ─────────────────────
    static void drawEnemy(int ex, int ey, bool isCrouching) {
        int h = isCrouching ? 20 : 32;
        std::vector<Point2D> body = {
            {ex,      ey + h},  // top centre
            {ex + 14, ey + h/2},
            {ex + 10, ey},
            {ex - 10, ey},
            {ex - 14, ey + h/2}
        };
        scanlineFill(body, RED);
        Renderer::filledCircle(ex, ey + h + 6, 8, RED);
        // eyes
        Renderer::filledCircle(ex - 2, ey + h + 8, 2, WHITE);
        Renderer::filledCircle(ex + 3, ey + h + 8, 2, WHITE);
        Renderer::filledCircle(ex - 2, ey + h + 8, 1, BLACK);
        Renderer::filledCircle(ex + 3, ey + h + 8, 1, BLACK);
    }
};
