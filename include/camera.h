#pragma once
// ============================================================
//  MEMBER 4 — 2D Viewing, Windowing & Clipping
//  camera.h
//  Handles: Window-to-Viewport mapping, Cohen-Sutherland line clip,
//           Liang-Barsky line clip, Sutherland-Hodgman polygon clip,
//           Scrolling camera that follows the player
// ============================================================
#include "renderer.h"
#include "filler.h"
#include "transform.h"
#include <vector>
#include <cmath>

// ── World & viewport extents ──────────────────────────────────
struct Viewport {
    float wxMin, wyMin, wxMax, wyMax;  // world window
    float vxMin, vyMin, vxMax, vyMax;  // screen viewport
};

class Camera {
public:
    float worldX;    // camera left edge in world coords
    float worldY;    // camera bottom edge
    float zoom;

    Camera() : worldX(0), worldY(0), zoom(1.0f) {}

    // Follow the player smoothly
    void follow(float px, float py) {
        float targetX = px - WIN_W * 0.35f;
        float targetY = py - WIN_H * 0.4f;
        // Lerp for smooth tracking
        worldX += (targetX - worldX) * 0.12f;
        worldY += (targetY - worldY) * 0.12f;
        if (worldX < 0) worldX = 0;
        if (worldY < 0) worldY = 0;
    }

    // ── 4a. Window-to-Viewport Mapping ────────────────────────
    // Projects world coords onto screen pixels.
    //   sx = vxMin + (wx - wxMin) / (wxMax - wxMin) * (vxMax - vxMin)
    void worldToScreen(float wx, float wy, int& sx, int& sy) const {
        sx = (int)((wx - worldX) * zoom);
        sy = (int)((wy - worldY) * zoom);
    }

    // ── 4b. Cohen-Sutherland Line Clipping ────────────────────
    // Divides space into a 3×3 region grid using 4-bit outcodes.
    // Bitwise AND → immediate trivial accept/reject.
    // Used for: platform edge lines, structural borders.

    // Outcode bit flags
    static const int CS_INSIDE = 0b0000;
    static const int CS_LEFT   = 0b0001;
    static const int CS_RIGHT  = 0b0010;
    static const int CS_BOTTOM = 0b0100;
    static const int CS_TOP    = 0b1000;

    static int computeOutcode(float x, float y,
                               float xmin, float ymin,
                               float xmax, float ymax) {
        int code = CS_INSIDE;
        if      (x < xmin) code |= CS_LEFT;
        else if (x > xmax) code |= CS_RIGHT;
        if      (y < ymin) code |= CS_BOTTOM;
        else if (y > ymax) code |= CS_TOP;
        return code;
    }

    // Returns true if line (x0,y0)-(x1,y1) is visible;
    // clips the coordinates to the window.
    static bool cohenSutherland(float& x0, float& y0,
                                 float& x1, float& y1,
                                 float xmin, float ymin,
                                 float xmax, float ymax) {
        int oc0 = computeOutcode(x0,y0,xmin,ymin,xmax,ymax);
        int oc1 = computeOutcode(x1,y1,xmin,ymin,xmax,ymax);

        while (true) {
            if (!(oc0 | oc1))  return true;   // trivial accept
            if   (oc0 & oc1)   return false;  // trivial reject

            int ocOut = oc0 ? oc0 : oc1;
            float x, y;

            if      (ocOut & CS_TOP)    { x = x0 + (x1-x0)*(ymax-y0)/(y1-y0); y = ymax; }
            else if (ocOut & CS_BOTTOM) { x = x0 + (x1-x0)*(ymin-y0)/(y1-y0); y = ymin; }
            else if (ocOut & CS_RIGHT)  { y = y0 + (y1-y0)*(xmax-x0)/(x1-x0); x = xmax; }
            else                        { y = y0 + (y1-y0)*(xmin-x0)/(x1-x0); x = xmin; }

            if (ocOut == oc0) { x0=x; y0=y; oc0=computeOutcode(x0,y0,xmin,ymin,xmax,ymax); }
            else              { x1=x; y1=y; oc1=computeOutcode(x1,y1,xmin,ymin,xmax,ymax); }
        }
    }

    // ── 4c. Liang-Barsky Parametric Clipping ──────────────────
    // Uses parametric line equations and t-values for fast clipping.
    // Better for dense scenes — fewer intersection calculations.
    // Used for: projectile trails, enemy line-of-sight.
    static bool liangBarsky(float& x0, float& y0,
                              float& x1, float& y1,
                              float xmin, float ymin,
                              float xmax, float ymax) {
        float dx = x1 - x0, dy = y1 - y0;
        float t0 = 0.0f, t1 = 1.0f;

        // p[i], q[i] for left, right, bottom, top boundaries
        float p[] = {-dx,  dx, -dy,  dy};
        float q[] = {x0-xmin, xmax-x0, y0-ymin, ymax-y0};

        for (int i = 0; i < 4; i++) {
            if (p[i] == 0.0f) {
                if (q[i] < 0) return false;  // parallel, outside
            } else {
                float t = q[i] / p[i];
                if (p[i] < 0) t0 = std::max(t0, t);  // entering
                else           t1 = std::min(t1, t);  // leaving
            }
            if (t0 > t1) return false;
        }
        // Update clipped endpoints using t values
        x1 = x0 + t1*dx;  y1 = y0 + t1*dy;
        x0 = x0 + t0*dx;  y0 = y0 + t0*dy;
        return true;
    }

    // ── 4d. Sutherland-Hodgman Polygon Clipping ───────────────
    // Clips a polygon against each viewport edge in turn.
    // Outputs a new clean vertex list — no half-drawn terrain.
    // Used for: solid ground/platform polygons at screen edges.
    static std::vector<Point2D> sutherlandHodgman(
            const std::vector<Point2D>& poly,
            float xmin, float ymin, float xmax, float ymax) {

        std::vector<Point2D> output = poly;

        // Clip against each of the 4 edges
        // Edge: 0=left, 1=right, 2=bottom, 3=top
        for (int edge = 0; edge < 4; edge++) {
            if (output.empty()) break;
            std::vector<Point2D> input = output;
            output.clear();
            int n = input.size();

            for (int i = 0; i < n; i++) {
                Point2D A = input[i];
                Point2D B = input[(i+1) % n];

                auto inside = [&](Point2D p) {
                    switch(edge) {
                        case 0: return p.x >= xmin;
                        case 1: return p.x <= xmax;
                        case 2: return p.y >= ymin;
                        case 3: return p.y <= ymax;
                    }
                    return true;
                };

                // Compute intersection of AB with edge
                auto intersect = [&]() -> Point2D {
                    float dx = B.x-A.x, dy = B.y-A.y;
                    float t = 0;
                    switch(edge) {
                        case 0: t=(xmin-A.x)/dx; break;
                        case 1: t=(xmax-A.x)/dx; break;
                        case 2: t=(ymin-A.y)/dy; break;
                        case 3: t=(ymax-A.y)/dy; break;
                    }
                    return {(int)(A.x+t*dx), (int)(A.y+t*dy)};
                };

                if (inside(A)) {
                    if (inside(B)) {
                        output.push_back(B);            // both inside
                    } else {
                        output.push_back(intersect());  // exit
                    }
                } else if (inside(B)) {
                    output.push_back(intersect());      // enter
                    output.push_back(B);
                }
                // else both outside → skip
            }
        }
        return output;
    }

    // ── 4e. Clipped line draw (Cohen-Sutherland + Bresenham) ──
    // Member 4's main drawing call: clip first, then draw.
    void drawClippedLine(float wx0, float wy0, float wx1, float wy1,
                          const Color& c) const {
        float x0=wx0, y0=wy0, x1=wx1, y1=wy1;
        float camR = worldX + WIN_W / zoom;
        float camT = worldY + WIN_H / zoom;

        if (!cohenSutherland(x0, y0, x1, y1, worldX, worldY, camR, camT)) return;

        int sx0, sy0, sx1, sy1;
        worldToScreen(x0, y0, sx0, sy0);
        worldToScreen(x1, y1, sx1, sy1);
        Renderer::bresenhamLine(sx0, sy0, sx1, sy1, c);
    }

    // ── 4f. Clipped polygon draw (Sutherland-Hodgman + scanline) ──
    void drawClippedPoly(const std::vector<Point2D>& worldPoly,
                          const Color& fillC, const Color& borderC) const {
        float camR = worldX + WIN_W / zoom;
        float camT = worldY + WIN_H / zoom;

        // Clip in world space
        auto clipped = sutherlandHodgman(worldPoly,
                                          worldX, worldY, camR, camT);
        if (clipped.size() < 3) return;

        // Convert to screen space
        std::vector<Point2D> screen;
        for (auto& p : clipped) {
            int sx, sy;
            worldToScreen(p.x, p.y, sx, sy);
            screen.push_back({sx, sy});
        }

        // Draw filled + outlined
        Filler::scanlineFill(screen, fillC);
        int n = screen.size();
        for (int i = 0; i < n; i++) {
            auto& a = screen[i];
            auto& b = screen[(i+1)%n];
            Renderer::bresenhamLine(a.x, a.y, b.x, b.y, borderC);
        }
    }

    // ── 4g. Background parallax layers ────────────────────────
    // Each layer scrolls at a different fraction of camera speed —
    // creates sense of depth without 3D geometry.
    void drawParallaxBackground(float t) const {
        // ── Layer 1: far mountains (20% camera speed) ─────────────
        float mOff = worldX * 0.20f;
        for (int i = 0; i < 5; i++) {
            int mx = (int)(80 + i*160 - (int)mOff % WIN_W);
            if (mx < -100 || mx > WIN_W+100) continue;
            std::vector<Point2D> mountain = {
                {mx,      50}, {mx+80,  50},
                {mx+80,  150}, {mx+40, 250}, {mx,     150}
            };
            Filler::scanlineFill(mountain, {0.4f,0.5f,0.6f});
        }

        // ── Layer 2: shearing clouds (40% camera speed) ───────────
        // Each cloud is a polygon centred at the origin.
        // Transform::shear(shx, 0) is applied before translation so
        // the shear pivots around the cloud's own centre.
        // shx oscillates sinusoidally — clouds stretch sideways and
        // snap back, clearly showing the shear transformation.
        {
            float cOff = worldX * 0.40f;
            float shx  = sinf(t * 0.9f) * 0.5f;   // ~7 s cycle
            Mat3  S    = Transform::shear(shx, 0.0f);

            // Cloud silhouette centred at (0,0) — 14 vertices
            const std::vector<Point2D> cloudTpl = {
                {-32,  0}, {-24, -8}, {-14,-13}, { -3,-15},
                {  8,-13}, { 18, -8}, { 28, -3}, { 32,  4},
                { 26, 11}, { 14, 13}, {  2, 14}, {-10, 12},
                {-22,  8}, {-32,  4}
            };

            for (int i = 0; i < 4; i++) {
                int cx = (int)(60 + i*210 - (int)cOff % (WIN_W+200));
                int cy = WIN_H - 80 - (i%2)*40;
                if (cx < -60 || cx > WIN_W+60) continue;

                // Shear around cloud centre, then translate to world pos
                auto sv = Transform::applyToPoly(cloudTpl, S);
                for (auto& v : sv) { v.x += cx; v.y += cy; }

                Filler::scanlineFill(sv, WHITE);
                int n = (int)sv.size();
                for (int j = 0; j < n; j++)
                    Renderer::bresenhamLine(sv[j].x, sv[j].y,
                                             sv[(j+1)%n].x, sv[(j+1)%n].y,
                                             {0.82f, 0.82f, 0.82f});
            }
        }
    }
};

