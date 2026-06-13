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
#include <cstdlib>
#include <algorithm>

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

struct Particle {
    float x, y;
    float vx, vy;
    float life;
    float size;
    Color color;
};

struct Star {
    int x, y;
    float twinkleSeed;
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
    float       dayPhase;
    float       damageFlash;
    float       shakePower;
    std::vector<Particle> particles;
    std::vector<Star>     stars;

    GameState()
        : phase(MENU), gameTime(0), walkCycle(0),
                    score(0), lives(3), deathTimer(0),
                    dayPhase(0.2f), damageFlash(0.0f), shakePower(0.0f) {
                stars.reserve(64);
                for (int i = 0; i < 64; i++) {
                        int sx = (i * 113) % WIN_W;
                        int sy = WIN_H - 60 - ((i * 67) % 240);
                        stars.push_back({sx, sy, (float)((i * 37) % 100) / 100.0f});
                }
        }

    void init() {
        level.init();
        player = PlayerState();
        player.x = 60; player.y = 120;
        camera = Camera();
        gameTime = 0;
        score = 0;
        lives = 3;
        walkCycle = 0;
        dayPhase = 0.2f;
        damageFlash = 0.0f;
        shakePower = 0.0f;
        particles.clear();
        phase = PLAYING;
    }

    // ── 5b. Update — called every frame ───────────────────────
    // Delta-time physics: distances are per-second, not per-frame,
    // so the game runs consistently at any FPS.
    void update(float dt) {
        if (phase != PLAYING) return;
        gameTime += dt;
        dayPhase = fmodf(gameTime / 48.0f, 1.0f);
        if (damageFlash > 0.0f) {
            damageFlash -= dt;
            if (damageFlash < 0.0f) damageFlash = 0.0f;
        }
        if (shakePower > 0.0f) {
            shakePower -= dt * 22.0f;
            if (shakePower < 0.0f) shakePower = 0.0f;
        }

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

        // Save ground state for Pillar 1 coyote time
        bool wasGrounded = player.onGround;

        // Player physics
        float fallSpeedBeforeUpdate = -player.vy;
        player.update(dt);

        // Platform collisions
        player.onGround = false;
        bool landedThisFrame = false;
        for (auto& p : level.platforms) {
            int sx0 = p.x, sx1 = p.x + p.w;
            int top  = p.y + p.h;
            // Check if player feet overlap platform top
            if (player.x+10 > sx0 && player.x-10 < sx1) {
                if (player.y >= (top-4) && player.y <= (top+fabsf(player.vy)*dt+2)
                    && player.vy <= 0) {
                    player.y = top;
                    if (!player.onGround) {
                        player.land();
                        landedThisFrame = true;
                    }
                }
            }
        }

        // ── Pillar 1: Wall collision detection ────────────────
        player.wallContactDir = 0;
        player.isWallSliding = false;
        if (!player.onGround && player.vy <= 0) {
            for (auto& p : level.platforms) {
                float pTop    = (float)(p.y + p.h);
                float pBottom = (float)p.y;
                float pRight  = (float)(p.x + p.w);
                float pLeft   = (float)p.x;
                float playerTop    = player.y + 35.0f;
                float playerBottom = player.y;
                // Vertical overlap required
                if (playerTop > pBottom + 4 && playerBottom < pTop - 4) {
                    // Right wall: player to the right, pressing left
                    if (fabsf(player.x - 10 - pRight) < 6.0f &&
                        player.targetSpeedX < -1.0f) {
                        player.wallContactDir = -1;
                        player.isWallSliding = true;
                    }
                    // Left wall: player to the left, pressing right
                    if (fabsf(player.x + 10 - pLeft) < 6.0f &&
                        player.targetSpeedX > 1.0f) {
                        player.wallContactDir = 1;
                        player.isWallSliding = true;
                    }
                }
            }
        }

        // ── Pillar 1: Coyote time — walked off ledge ──────────
        if (wasGrounded && !player.onGround && !player.didJump) {
            player.coyoteTimer = 0.10f;  // 100ms grace period
        }
        player.didJump = false;

        if (landedThisFrame && fallSpeedBeforeUpdate > 170.0f) {
            spawnDustBurst(player.x, player.y, fallSpeedBeforeUpdate);
        }

        // Floor safety
        if (player.y < 20) {
            player.y = 20;
            if (player.vy < 0) {
                lives--;
                damageFlash = 0.22f;
                shakePower = 7.5f;
                respawn();
                return;
            }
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
                spawnCoinBurst(c.x, c.y);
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
                damageFlash = 0.30f;
                shakePower = 10.0f;
                spawnDustBurst(player.x, player.y + 8.0f, 220.0f);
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
        updateParticles(dt);
    }

    void respawn() {
        player.x = 60; player.y = 120;
        player.vx = 0; player.vy = 0;
        player.idle();
        if (lives <= 0) phase = DEAD;
    }

    static Color mixColor(const Color& a, const Color& b, float t) {
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        return Color(
            a.r + (b.r - a.r) * t,
            a.g + (b.g - a.g) * t,
            a.b + (b.b - a.b) * t
        );
    }

    void spawnDustBurst(float x, float y, float impact) {
        int count = 6 + (int)(impact / 70.0f);
        if (count > 16) count = 16;
        for (int i = 0; i < count; i++) {
            float spread = ((float)((i * 23) % 100) / 100.0f) - 0.5f;
            Particle p;
            p.x = x + spread * 24.0f;
            p.y = y + 2.0f;
            p.vx = spread * 170.0f;
            p.vy = 40.0f + (float)((i * 19) % 60);
            p.life = 0.35f + (float)((i * 13) % 40) / 100.0f;
            p.size = 2.0f + (float)((i * 7) % 20) / 10.0f;
            p.color = Color(0.78f, 0.70f, 0.56f);
            particles.push_back(p);
        }
    }

    void spawnCoinBurst(float x, float y) {
        for (int i = 0; i < 10; i++) {
            float a = (2.0f * PI * i) / 10.0f;
            Particle p;
            p.x = x;
            p.y = y;
            p.vx = cosf(a) * (70.0f + (i % 3) * 20.0f);
            p.vy = sinf(a) * (70.0f + (i % 4) * 18.0f) + 40.0f;
            p.life = 0.32f + (i % 4) * 0.05f;
            p.size = 2.0f;
            p.color = (i % 2 == 0) ? GOLD : YELLOW;
            particles.push_back(p);
        }
    }

    void updateParticles(float dt) {
        for (auto& p : particles) {
            p.life -= dt;
            p.vy -= 250.0f * dt;
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.size *= 0.98f;
        }
        particles.erase(
            std::remove_if(particles.begin(), particles.end(),
                           [](const Particle& p) { return p.life <= 0.0f || p.size < 0.6f; }),
            particles.end());
    }

    // ── 5c. Draw the entire scene ─────────────────────────────
    void draw() const {
        float sunHeight = 0.5f + 0.5f * sinf(dayPhase * 2.0f * PI - PI * 0.5f);

        Color nightBottom(0.03f, 0.05f, 0.13f);
        Color nightTop(0.02f, 0.03f, 0.08f);
        Color dayBottom(0.45f, 0.68f, 0.96f);
        Color dayTop(0.78f, 0.89f, 1.00f);

        Color skyBottom = mixColor(nightBottom, dayBottom, sunHeight);
        Color skyTop = mixColor(nightTop, dayTop, sunHeight);

        for (int row = 0; row < WIN_H; row++) {
            float t = (float)row / WIN_H;
            Color sky = mixColor(skyBottom, skyTop, t);
            Renderer::bresenhamLine(0, row, WIN_W, row, sky);
        }

        float nightAmount = 1.0f - sunHeight;
        if (nightAmount > 0.25f) {
            for (auto& s : stars) {
                float twinkle = 0.6f + 0.4f * sinf(gameTime * 2.3f + s.twinkleSeed * 6.0f);
                float b = (0.55f + twinkle * 0.45f) * (nightAmount - 0.2f);
                if (b < 0.0f) b = 0.0f;
                Color c(b, b, b * 0.95f);
                Renderer::myPutPixel(s.x, s.y, c);
            }
        }

        int sunX = 80 + (int)((WIN_W - 160) * dayPhase);
        int sunY = 360 + (int)(sinf(dayPhase * 2.0f * PI) * 180.0f);
        drawSun(sunX, sunY, gameTime * 45.0f);

        int moonX = 80 + (int)((WIN_W - 160) * fmodf(dayPhase + 0.5f, 1.0f));
        int moonY = 360 + (int)(sinf((dayPhase + 0.5f) * 2.0f * PI) * 180.0f);
        if (nightAmount > 0.18f) {
            Renderer::filledCircle(moonX, moonY, 18, Color(0.9f, 0.92f, 1.0f));
            Renderer::filledCircle(moonX + 6, moonY + 2, 16, skyTop);
        }

        float shakeX = 0.0f;
        float shakeY = 0.0f;
        if (shakePower > 0.0f) {
            shakeX = ((float)(std::rand() % 200) / 100.0f - 1.0f) * shakePower;
            shakeY = ((float)(std::rand() % 200) / 100.0f - 1.0f) * shakePower;
        }

        glPushMatrix();
        glTranslatef(shakeX, shakeY, 0.0f);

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
                float cosA = fabsf(cosf(c.angle * PI / 180.0f));
                int r = (int)(10 * cosA + 1);
                Filler::drawCoin(sx, sy, r < 2 ? 2 : r);
            }
        }

        // Particle effects
        for (auto& p : particles) {
            int sx, sy;
            camera.worldToScreen(p.x, p.y, sx, sy);
            if (sx > -8 && sx < WIN_W + 8 && sy > -8 && sy < WIN_H + 8)
                Renderer::filledCircle(sx, sy, (int)p.size, p.color);
        }

        // Enemies
        for (auto& e : level.enemies) {
            int sx, sy;
            camera.worldToScreen(e.x, e.y, sx, sy);
            if (sx > -30 && sx < WIN_W+30) {
                Renderer::filledCircle(sx, sy - 6, 12, Color(0.08f, 0.08f, 0.08f));
                bool crouch = (e.state == CROUCH);
                Filler::drawEnemy(sx, sy, crouch);
            }
        }

        // Player — with walk-cycle leg offset + Pillar 1 lean
        {
            int sx, sy;
            camera.worldToScreen(player.x, player.y, sx, sy);
            Renderer::filledCircle(sx, sy - 7, 14, Color(0.08f, 0.08f, 0.08f));

            // Pillar 1: Running lean — tilt sprite via GL rotation
            glPushMatrix();
            glTranslatef((float)sx, (float)sy, 0.0f);
            glRotatef(player.leanAngle, 0.0f, 0.0f, 1.0f);
            glTranslatef(-(float)sx, -(float)sy, 0.0f);

            Filler::drawPlayer(sx, sy, player.facingRight,
                               player.isSquashed, player.isStretched,
                               player.squashAmount);
            if (fabsf(player.vx) > 20.0f) {
                float legSwing = sinf(walkCycle * 2.0f * PI) * 8.0f;
                Renderer::bresenhamLine(sx-6, sy-14, sx-6+(int)legSwing, sy-28, BROWN);
                Renderer::bresenhamLine(sx+6, sy-14, sx+6-(int)legSwing, sy-28, BROWN);
            }

            // Pillar 1: Wall slide spark indicator
            if (player.isWallSliding) {
                int sparkDir = (player.wallContactDir > 0) ? 6 : -6;
                for (int i = 0; i < 3; i++) {
                    int sparkY = sy + 5 + i * 8;
                    Renderer::myPutPixel(sx + sparkDir, sparkY, YELLOW);
                    Renderer::myPutPixel(sx + sparkDir + 1, sparkY + 1, ORANGE);
                }
            }

            glPopMatrix();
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

        glPopMatrix();

        drawHUD();

        if (damageFlash > 0.0f) {
            float a = damageFlash / 0.30f;
            Color overlay(0.35f * a, 0.04f * a, 0.04f * a);
            Filler::fillRect(0, 0, WIN_W, WIN_H, overlay);
        }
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
        Filler::fillRect(8, WIN_H-38, 314, 30, Color(0.05f, 0.07f, 0.1f));
        Renderer::drawRect(8, WIN_H-38, 314, 30, GRAY);

        drawText("SCORE:", 14, WIN_H-24, WHITE);
        drawNumber(score, 70, WIN_H-24, YELLOW);

        for (int i = 0; i < lives; i++) {
            Renderer::filledCircle(150 + i*22, WIN_H-20, 8, RED);
            Renderer::midpointCircle(150 + i*22, WIN_H-20, 8, WHITE);
        }

        float progress = player.x / level.goalX;
        if (progress < 0.0f) progress = 0.0f;
        if (progress > 1.0f) progress = 1.0f;
        int progX = 330;
        int progY = WIN_H - 30;
        int progW = 210;
        int progH = 16;
        Filler::fillRect(progX, progY, progW, progH, Color(0.1f, 0.1f, 0.12f));
        Filler::fillRect(progX+2, progY+2, (int)((progW-4) * progress), progH-4, Color(0.2f, 0.8f, 0.3f));
        Renderer::drawRect(progX, progY, progW, progH, WHITE);
        drawText("FINISH", progX + progW + 8, progY + 3, WHITE);

        char tbuf[24];
        std::snprintf(tbuf, sizeof(tbuf), "TIME %.1fs", gameTime);
        drawText(tbuf, 10, WIN_H - 52, WHITE);

        if (player.dashCooldown <= 0)
            drawText("DASH READY", 560, WIN_H - 24, SKYBLUE);
        else
            drawText("DASH CHARGING", 560, WIN_H - 24, Color(0.7f, 0.7f, 0.7f));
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
