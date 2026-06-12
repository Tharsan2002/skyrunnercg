#pragma once
// ============================================================
//  MEMBER 5 — Animation & Game Loop
//  gameloop.h
//  Handles: 60-FPS real-time loop, delta-time physics,
//           Anticipation/Follow-through (enemy AI),
//           Periodic motion loop (walk cycle, parallax),
//           Collision detection, score, level state
// ============================================================
#include "renderer.h"
#include "filler.h"
#include "transform.h"
#include "camera.h"
#include <vector>
#include <string>
#include <cstdio>

// ── Platform definition ───────────────────────────────────────
struct Platform {
    int x, y, w, h;     // world coords
    Color topColor;
    Color sideColor;
};

// ── Coin definition ───────────────────────────────────────────
struct Coin {
    float x, y;
    bool  collected;
    float angle;        // rotation angle for spin
};

// ── Enemy with anticipation animation ────────────────────────
// Implements: Anticipation (crouch before jump) + Follow-through
enum EnemyState { PATROL, CROUCH, JUMPING, RETURNING };

struct Enemy {
    float x, y;
    float vx, vy;
    float startX;
    EnemyState state;
    float stateTimer;   // countdown for state transitions
    bool  onGround;
    float patrolDir;    // +1 or -1

    Enemy(float wx, float wy)
        : x(wx), y(wy), vx(0), vy(0), startX(wx),
          state(PATROL), stateTimer(3.0f),
          onGround(true), patrolDir(1.0f) {}

    // ── 5a. Anticipation + Follow-through AI ─────────────────
    // ANTICIPATION: enemy crouches briefly before lunging —
    // telegraphs the action so the player can react.
    // FOLLOW-THROUGH: slight overshoot on landing before settling.
    void update(float dt, float playerX) {
        const float gravity = 600.0f;
        if (!onGround) vy -= gravity * dt;
        y += vy * dt;
        x += vx * dt;

        stateTimer -= dt;

        switch (state) {
            case PATROL:
                vx = patrolDir * 60.0f;
                if (stateTimer <= 0) {
                    // Begin anticipation: crouch for 0.4s
                    state = CROUCH;
                    stateTimer = 0.4f;
                    vx = 0;
                }
                if (x < startX - 80) patrolDir =  1.0f;
                if (x > startX + 80) patrolDir = -1.0f;
                break;

            case CROUCH:
                // Anticipation phase — enemy squats down (handled in draw)
                if (stateTimer <= 0) {
                    // Launch the jump toward player
                    float dir = (playerX > x) ? 1.0f : -1.0f;
                    vx = dir * 160.0f;
                    vy = 320.0f;
                    onGround = false;
                    state = JUMPING;
                    stateTimer = 1.5f;
                }
                break;

            case JUMPING:
                if (onGround || stateTimer <= 0) {
                    // Follow-through: slight overshoot deceleration
                    vx *= 0.5f;
                    state = RETURNING;
                    stateTimer = 2.0f;
                }
                break;

            case RETURNING:
                // Walk back to patrol zone
                vx = (startX > x) ? 50.0f : -50.0f;
                if (stateTimer <= 0) {
                    state = PATROL;
                    stateTimer = 3.0f;
                }
                break;
        }
    }
};

// ── Level data ────────────────────────────────────────────────
struct Level {
    std::vector<Platform> platforms;
    std::vector<Coin>     coins;
    std::vector<Enemy>    enemies;
    int   goalX, goalY;      // flag position
    float width;             // total level width

    void init() {
        platforms.clear(); coins.clear(); enemies.clear();

        // Ground
        platforms.push_back({  0,  80, 400,  30, GREEN, BROWN});
        platforms.push_back({450,  80, 200,  30, GREEN, BROWN});
        platforms.push_back({700, 130, 150,  25, GREEN, BROWN});
        platforms.push_back({900,  80, 300,  30, GREEN, BROWN});
        platforms.push_back({1260,180, 120,  25, {0.3f,0.7f,0.3f}, BROWN});
        platforms.push_back({1430, 80, 350,  30, GREEN, BROWN});
        platforms.push_back({1830,130, 200,  25, GREEN, BROWN});

        // Coins
        float coinY = 130;
        for (int i = 0; i < 12; i++) {
            coins.push_back({(float)(80 + i*150), coinY, false, 0.0f});
        }

        // Enemies
        enemies.push_back(Enemy(500, 112));
        enemies.push_back(Enemy(950, 112));
        enemies.push_back(Enemy(1470,112));

        goalX = 1950;
        goalY = 112;
        width = 2100.0f;
    }
};

// ── Main game state ───────────────────────────────────────────
struct GameState {
    enum Phase { MENU, PLAYING, WIN, DEAD };
    Phase phase;
    PlayerState player;
    Level       level;
    Camera      camera;
    float       gameTime;    // total elapsed seconds
    float       walkCycle;   // for periodic walk animation
    int         score;
    int         lives;
    float       deathTimer;

    GameState()
        : phase(MENU), gameTime(0), walkCycle(0),
          score(0), lives(3), deathTimer(0) {}

    void init() {
        level.init();
        player = PlayerState();
        player.x = 60; player.y = 120;
        camera = Camera();
        gameTime = 0; score = 0;
        phase = PLAYING;
    }

    // ── 5b. Update — called every frame ───────────────────────
    // Delta-time physics: distances are per-second, not per-frame,
    // so the game runs consistently at any FPS.
    void update(float dt) {
        if (phase != PLAYING) return;
        gameTime += dt;

        // ── Periodic walk cycle animation ─────────────────────
        // Walks at 6 cycles/second when moving; frames sync with
        // rotation increments to avoid wagon-wheel aliasing.
        if (fabsf(player.vx) > 20.0f)
            walkCycle = fmodf(walkCycle + dt * 6.0f, 1.0f);
        else
            walkCycle = 0.0f; // snap to rest pose when idle

        // Coin spin angle (periodic motion)
        for (auto& c : level.coins)
            if (!c.collected) c.angle = fmodf(c.angle + 180.0f*dt, 360.0f);

        // Player physics
        player.update(dt);

        // Platform collisions
        player.onGround = false;
        for (auto& p : level.platforms) {
            int sx0 = p.x, sx1 = p.x + p.w;
            int top  = p.y + p.h;
            // Check if player feet overlap platform top
            if (player.x+10 > sx0 && player.x-10 < sx1) {
                if (player.y >= (top-4) && player.y <= (top+fabsf(player.vy)*dt+2)
                    && player.vy <= 0) {
                    player.y = top;
                    player.land();
                }
            }
        }

        // Floor safety
        if (player.y < 20) {
            player.y = 20;
            if (player.vy < 0) { lives--; respawn(); return; }
        }

        // Speed stretch trigger
        if (fabsf(player.vx) > 150.0f) player.triggerStretch();

        // Coin collection
        for (auto& c : level.coins) {
            if (!c.collected &&
                fabsf(player.x - c.x) < 20 &&
                fabsf(player.y - c.y) < 20) {
                c.collected = true;
                score += 10;
            }
        }

        // Enemy update + player collision
        for (auto& e : level.enemies) {
            e.update(dt, player.x);
            // Ground for enemy
            e.onGround = false;
            for (auto& p : level.platforms) {
                int top = p.y + p.h;
                if (e.x+12>p.x && e.x-12<p.x+p.w &&
                    e.y>=(top-4) && e.y<=(top+10) && e.vy<=0) {
                    e.y = top; e.vy = 0; e.onGround = true;
                }
            }
            if (e.y < 20) e.y = 20;

            // Player-enemy collision → lose life
            if (fabsf(player.x - e.x) < 22 &&
                fabsf(player.y - e.y) < 40) {
                lives--;
                respawn();
                return;
            }
        }

        // Goal reached
        if (fabsf(player.x - level.goalX) < 30 &&
            fabsf(player.y - level.goalY) < 60) {
            score += 100;
            phase = WIN;
        }

        // Camera follow
        camera.follow(player.x, player.y);
    }

    void respawn() {
        player.x = 60; player.y = 120;
        player.vx = 0; player.vy = 0;
        if (lives <= 0) phase = DEAD;
    }

    // ── 5c. Draw the entire scene ─────────────────────────────
    void draw() const {
        // Sky gradient (approximated with horizontal bands)
        for (int row = 0; row < WIN_H; row++) {
            float t = (float)row / WIN_H;
            Color sky(0.3f + t*0.3f, 0.55f + t*0.15f, 0.9f + t*0.05f);
            Renderer::bresenhamLine(0, row, WIN_W, row, sky);
        }

        // Rotating sun — fixed screen-space position, spins via rotation matrix
        drawSun(WIN_W - 70, WIN_H - 70, gameTime * 45.0f);

        // Parallax background
        camera.drawParallaxBackground(gameTime);

        // Platforms (clipped polygons)
        for (auto& p : level.platforms) {
            std::vector<Point2D> top = {
                {p.x,     p.y+p.h},
                {p.x+p.w, p.y+p.h},
                {p.x+p.w, p.y+p.h+4},
                {p.x,     p.y+p.h+4}
            };
            std::vector<Point2D> side = {
                {p.x,     p.y},
                {p.x+p.w, p.y},
                {p.x+p.w, p.y+p.h},
                {p.x,     p.y+p.h}
            };
            camera.drawClippedPoly(top,  p.topColor,  DARKGRAY);
            camera.drawClippedPoly(side, p.sideColor, DARKGRAY);
        }

        // Ladder (example, between two platforms)
        {
            int lx, ly;
            camera.worldToScreen(450, 80, lx, ly);
            Renderer::drawLadder(lx+10, ly, 20, 60, 5, BROWN);
        }

        // Coins
        for (auto& c : level.coins) {
            if (c.collected) continue;
            int sx, sy;
            camera.worldToScreen(c.x, c.y, sx, sy);
            if (sx > -20 && sx < WIN_W+20) {
                // Apply rotation transform via coin angle
                // Coin width shrinks by cos(angle) to simulate 3D spin
                float cosA = fabsf(cosf(c.angle * PI / 180.0f));
                int r = (int)(10 * cosA + 1);
                Filler::drawCoin(sx, sy, r < 2 ? 2 : r);
            }
        }

        // Enemies
        for (auto& e : level.enemies) {
            int sx, sy;
            camera.worldToScreen(e.x, e.y, sx, sy);
            if (sx > -30 && sx < WIN_W+30) {
                bool crouch = (e.state == CROUCH);
                Filler::drawEnemy(sx, sy, crouch);
            }
        }

        // Player — with walk-cycle leg offset
        {
            int sx, sy;
            camera.worldToScreen(player.x, player.y, sx, sy);
            Filler::drawPlayer(sx, sy, player.facingRight,
                               player.isSquashed, player.isStretched);
            // Animated walk: swing legs via Bresenham lines
            if (fabsf(player.vx) > 20.0f) {
                float legSwing = sinf(walkCycle * 2.0f * PI) * 8.0f;
                Renderer::bresenhamLine(sx-6, sy-14, sx-6+(int)legSwing, sy-28, BROWN);
                Renderer::bresenhamLine(sx+6, sy-14, sx+6-(int)legSwing, sy-28, BROWN);
            }
        }

        // Goal flag
        {
            int gx, gy;
            camera.worldToScreen(level.goalX, level.goalY, gx, gy);
            if (gx > 0 && gx < WIN_W) {
                Renderer::bresenhamLine(gx, gy, gx, gy+60, WHITE);
                Filler::fillRect(gx, gy+45, 20, 15, {0.9f,0.1f,0.1f});
            }
        }

        drawHUD();
    }

    // ── 5e. Rotating sun (uses Transform::rotation matrix) ───────
    // Rays are defined along the +x axis then rotated with a
    // homogeneous rotation matrix so the whole burst spins each frame.
    static void drawSun(int cx, int cy, float angleDeg) {
        const int numRays  = 8;
        const float inner  = 27.0f;   // ray start radius
        const float outer  = 44.0f;   // ray end radius

        for (int i = 0; i < numRays; i++) {
            float a = angleDeg + (360.0f / numRays) * i;
            Mat3 R = Transform::rotation(a);   // rotate around origin

            // Start and end points along +x, then rotate
            float x0 = inner, y0 = 0.0f;
            float x1 = outer, y1 = 0.0f;
            R.apply(x0, y0);
            R.apply(x1, y1);

            // Two parallel lines per ray for visible thickness
            Renderer::bresenhamLine(cx+(int)x0,   cy+(int)y0,
                                     cx+(int)x1,   cy+(int)y1,   YELLOW);
            float x2 = inner, y2 = 1.0f;
            float x3 = outer, y3 = 1.0f;
            R.apply(x2, y2);
            R.apply(x3, y3);
            Renderer::bresenhamLine(cx+(int)x2,   cy+(int)y2,
                                     cx+(int)x3,   cy+(int)y3,   ORANGE);
        }

        // Sun body drawn after rays so it covers the inner ray ends
        Renderer::filledCircle(cx, cy, 22, YELLOW);
        Renderer::midpointCircle(cx, cy, 22, ORANGE);
        Renderer::filledCircle(cx, cy, 14, {1.0f, 0.95f, 0.4f});  // bright core
    }

    // ── 5d. HUD ───────────────────────────────────────────────
    void drawHUD() const {
        // Score bar background
        Filler::fillRect(10, WIN_H-30, 200, 20, {0,0,0});
        Renderer::drawRect(10, WIN_H-30, 200, 20, GRAY);

        // Lives as filled circles
        for (int i = 0; i < lives; i++)
            Renderer::filledCircle(240 + i*22, WIN_H-20, 8, RED);

        // Render score as pixel text (simple bitmap digit lines)
        drawText("SCORE:", 12, WIN_H-24, WHITE);
        drawNumber(score, 70, WIN_H-24, YELLOW);
    }

    static void drawText(const char* s, int x, int y, const Color& c) {
        glColor3f(c.r, c.g, c.b);
        glRasterPos2i(x, y);
        for (int i = 0; s[i]; i++)
            glutBitmapCharacter(GLUT_BITMAP_8_BY_13, s[i]);
    }

    static void drawNumber(int n, int x, int y, const Color& c) {
        char buf[16]; sprintf(buf, "%d", n);
        drawText(buf, x, y, c);
    }

    static void drawDigit(int d, int x, int y, const Color& c) {
        char buf[2] = { (char)('0' + d), '\0' };
        drawText(buf, x, y, c);
    }
};
