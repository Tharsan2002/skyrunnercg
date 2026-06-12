#pragma once
// ============================================================
//  MEMBER 1 — Rendering Engine
//  renderer.h
//  Handles: myPutPixel, Bresenham's Line, Midpoint Circle,
//           Double Buffering setup
// ============================================================
#include <GL/glut.h>
#include <cmath>
#include <vector>

// Window dimensions
const int WIN_W = 800;
const int WIN_H = 600;

// ── Colour helper ────────────────────────────────────────────
struct Color {
    float r, g, b;
    Color(float r=1,float g=1,float b=1): r(r),g(g),b(b){}
};

// Common colours
const Color WHITE  (1.0f, 1.0f, 1.0f);
const Color BLACK  (0.0f, 0.0f, 0.0f);
const Color RED    (0.9f, 0.2f, 0.2f);
const Color GREEN  (0.2f, 0.8f, 0.3f);
const Color BLUE   (0.2f, 0.4f, 0.9f);
const Color YELLOW (1.0f, 0.9f, 0.1f);
const Color ORANGE (1.0f, 0.55f,0.1f);
const Color BROWN  (0.5f, 0.3f, 0.1f);
const Color SKYBLUE(0.4f, 0.7f, 1.0f);
const Color GRAY   (0.5f, 0.5f, 0.5f);
const Color DARKGRAY(0.3f,0.3f,0.3f);
const Color PURPLE (0.6f, 0.2f, 0.8f);
const Color PINK   (1.0f, 0.6f, 0.7f);
const Color GOLD   (1.0f, 0.8f, 0.0f);

// ── MEMBER 1: Core drawing primitives ────────────────────────
class Renderer {
public:
    // ── 1a. Custom pixel plotter (wraps OpenGL point) ─────────
    // All drawing algorithms funnel through here.
    static void myPutPixel(int x, int y, const Color& c) {
        glColor3f(c.r, c.g, c.b);
        glBegin(GL_POINTS);
            glVertex2i(x, y);
        glEnd();
    }

    // ── 1b. Bresenham's Line Algorithm ────────────────────────
    // Uses only integer arithmetic — no float rounding.
    // Used for: platform edges, ladder rungs, structural borders.
    static void bresenhamLine(int x0, int y0, int x1, int y1, const Color& c) {
        int dx = abs(x1 - x0), dy = abs(y1 - y0);
        int sx = (x0 < x1) ? 1 : -1;
        int sy = (y0 < y1) ? 1 : -1;
        int err = dx - dy;

        while (true) {
            myPutPixel(x0, y0, c);
            if (x0 == x1 && y0 == y1) break;
            int e2 = 2 * err;
            if (e2 > -dy) { err -= dy; x0 += sx; }
            if (e2 <  dx) { err += dx; y0 += sy; }
        }
    }

    // ── 1c. Midpoint Circle Algorithm with 8-way symmetry ─────
    // Calculates one octant and reflects across all 8 to minimise
    // computation — key optimisation for real-time game loops.
    // Used for: coins, wheels, cannon balls.
    static void midpointCircle(int cx, int cy, int r, const Color& c) {
        int x = 0, y = r;
        int d = 1 - r;          // initial decision parameter

        auto plot8 = [&](int px, int py) {
            // Reflect the point across all 8 octants
            myPutPixel(cx+px, cy+py, c);
            myPutPixel(cx-px, cy+py, c);
            myPutPixel(cx+px, cy-py, c);
            myPutPixel(cx-px, cy-py, c);
            myPutPixel(cx+py, cy+px, c);
            myPutPixel(cx-py, cy+px, c);
            myPutPixel(cx+py, cy-px, c);
            myPutPixel(cx-py, cy-px, c);
        };

        while (x <= y) {
            plot8(x, y);
            if (d < 0)      d += 2*x + 3;
            else          { d += 2*(x-y) + 5; y--; }
            x++;
        }
    }

    // ── 1d. Filled circle (uses midpoint + horizontal spans) ──
    static void filledCircle(int cx, int cy, int r, const Color& c) {
        int x = 0, y = r, d = 1 - r;
        auto hspan = [&](int px, int py) {
            bresenhamLine(cx-px, cy+py, cx+px, cy+py, c);
            bresenhamLine(cx-px, cy-py, cx+px, cy-py, c);
            bresenhamLine(cx-py, cy+px, cx+py, cy+px, c);
            bresenhamLine(cx-py, cy-px, cx+py, cy-px, c);
        };
        while (x <= y) {
            hspan(x, y);
            if (d < 0) d += 2*x + 3;
            else     { d += 2*(x-y) + 5; y--; }
            x++;
        }
    }

    // ── 1e. Draw rectangle wireframe using Bresenham lines ────
    static void drawRect(int x, int y, int w, int h, const Color& c) {
        bresenhamLine(x,   y,   x+w, y,   c);
        bresenhamLine(x+w, y,   x+w, y+h, c);
        bresenhamLine(x+w, y+h, x,   y+h, c);
        bresenhamLine(x,   y+h, x,   y,   c);
    }

    // ── 1f. Draw a ladder (multiple horizontal rungs) ─────────
    static void drawLadder(int x, int y, int w, int h, int rungs, const Color& c) {
        // Two vertical rails
        bresenhamLine(x,   y, x,   y+h, c);
        bresenhamLine(x+w, y, x+w, y+h, c);
        // Horizontal rungs evenly spaced
        int spacing = h / (rungs + 1);
        for (int i = 1; i <= rungs; i++) {
            int ry = y + i * spacing;
            bresenhamLine(x, ry, x+w, ry, c);
        }
    }
};
