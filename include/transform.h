#pragma once
// ============================================================
//  MEMBER 3 — 2D Geometric Transformations & Physics
//  transform.h
//  Handles: Homogeneous 3×3 matrices, Translation, Rotation,
//           Scaling, Reflection, Shearing, Composite transforms,
//           Squash & Stretch animation principle
// ============================================================
#include "renderer.h"
#include <cmath>
#include <vector>

const float PI = 3.14159265f;

// ── 3×3 Homogeneous Matrix ────────────────────────────────────
// All 2D transforms in homogeneous coords: point = [x, y, 1]^T
// Enables combining translation + rotation + scale in one multiply.
struct Mat3 {
    float m[3][3];

    Mat3() {
        // initialise as identity
        for (int i=0;i<3;i++) for (int j=0;j<3;j++)
            m[i][j] = (i==j) ? 1.0f : 0.0f;
    }

    // Matrix multiply: this * other
    Mat3 operator*(const Mat3& o) const {
        Mat3 r;
        for (int i=0;i<3;i++)
            for (int j=0;j<3;j++) {
                r.m[i][j] = 0;
                for (int k=0;k<3;k++)
                    r.m[i][j] += m[i][k] * o.m[k][j];
            }
        return r;
    }

    // Apply matrix to a 2D point (homogeneous: w=1)
    void apply(float& x, float& y) const {
        float nx = m[0][0]*x + m[0][1]*y + m[0][2];
        float ny = m[1][0]*x + m[1][1]*y + m[1][2];
        x = nx; y = ny;
    }
};

// ── Transform factory functions ──────────────────────────────
class Transform {
public:
    // ── 3a. Translation Matrix ────────────────────────────────
    // Moves object by (tx, ty). Used for: running, falling, jumping.
    //  | 1  0  tx |
    //  | 0  1  ty |
    //  | 0  0  1  |
    static Mat3 translation(float tx, float ty) {
        Mat3 T;
        T.m[0][2] = tx;
        T.m[1][2] = ty;
        return T;
    }

    // ── 3b. Rotation Matrix (around pivot xr, yr) ─────────────
    // Rotates by angle θ (degrees). Used for: coin spin, wheel.
    // Composite: T(xr,yr) * R(θ) * T(-xr,-yr)
    static Mat3 rotation(float angleDeg, float xr=0, float yr=0) {
        float rad = angleDeg * PI / 180.0f;
        float cosA = cosf(rad), sinA = sinf(rad);

        // Pure rotation about origin
        Mat3 R;
        R.m[0][0] =  cosA; R.m[0][1] = -sinA;
        R.m[1][0] =  sinA; R.m[1][1] =  cosA;

        // Translate pivot to origin, rotate, translate back
        Mat3 Tp  = translation( xr,  yr);
        Mat3 Tpn = translation(-xr, -yr);
        return Tp * R * Tpn;
    }

    // ── 3c. Scaling Matrix (around pivot sx, sy) ──────────────
    // Uniform: sx==sy → preserves shape.
    // Non-uniform: squash/stretch effect.
    //  | sx  0   0 |
    //  | 0   sy  0 |
    //  | 0   0   1 |
    static Mat3 scaling(float sx, float sy, float cx=0, float cy=0) {
        Mat3 S;
        S.m[0][0] = sx;
        S.m[1][1] = sy;
        // Scale around centre (cx,cy)
        Mat3 Tc  = translation( cx,  cy);
        Mat3 Tcn = translation(-cx, -cy);
        return Tc * S * Tcn;
    }

    // ── 3d. Reflection Matrix ─────────────────────────────────
    // Flip sprite horizontally (across y-axis) for left/right walk.
    //  | -1  0  2*cx |
    //  |  0  1  0    |
    //  |  0  0  1    |
    static Mat3 reflectX(float cx=0) {
        Mat3 R;
        R.m[0][0] = -1.0f;
        R.m[0][2] = 2.0f * cx;  // reflect around x=cx
        return R;
    }

    // Flip vertically (across x-axis) — for wall bounce
    static Mat3 reflectY(float cy=0) {
        Mat3 R;
        R.m[1][1] = -1.0f;
        R.m[1][2] = 2.0f * cy;
        return R;
    }

    // ── 3e. Shearing Matrix ───────────────────────────────────
    // Slant the sprite — used for speed-dash effect.
    //  | 1   shx  0 |
    //  | shy  1   0 |
    //  | 0    0   1 |
    static Mat3 shear(float shx, float shy) {
        Mat3 S;
        S.m[0][1] = shx;
        S.m[1][0] = shy;
        return S;
    }

    // ── 3f. Composite Transformation ──────────────────────────
    // IMPORTANT: matrix multiplication is NOT commutative.
    // Always apply in order: Scale → Rotate → Translate.
    // Combine them into ONE matrix first to skip intermediate points.
    static Mat3 composite(float tx, float ty,
                           float angleDeg,
                           float sx, float sy,
                           float pivotX=0, float pivotY=0) {
        Mat3 S = scaling(sx, sy, pivotX, pivotY);
        Mat3 R = rotation(angleDeg, pivotX, pivotY);
        Mat3 T = translation(tx, ty);
        return T * R * S;   // SRT order
    }

    // ── Apply transform to a list of polygon vertices ─────────
    static std::vector<Point2D> applyToPoly(
            const std::vector<Point2D>& poly, const Mat3& M) {
        std::vector<Point2D> out;
        for (auto& p : poly) {
            float x = p.x, y = p.y;
            M.apply(x, y);
            out.push_back({(int)x, (int)y});
        }
        return out;
    }
};

// ── Player physics state (owned by Member 3) ─────────────────
struct PlayerState {
    float x, y;           // world position
    float vx, vy;         // velocity
    float angle;          // rotation (for coin/wheel)
    bool  onGround;
    bool  facingRight;
    bool  isSquashed;     // squash on landing
    bool  isStretched;    // stretch on sprint
    int   squashTimer;    // frames remaining for squash
    int   stretchTimer;
    bool  isDashing;

    // Composite transform for current frame
    Mat3 worldTransform;

    PlayerState()
        : x(100), y(200), vx(0), vy(0), angle(0),
          onGround(false), facingRight(true),
          isSquashed(false), isStretched(false),
          squashTimer(0), stretchTimer(0), isDashing(false) {}

    // ── 3g. Update physics with delta-time ────────────────────
    // Variable-distance per frame (not fixed stepping) to simulate
    // realistic gravity, deceleration, player inertia.
    void update(float dt, float gravity = 600.0f) {
        const float friction   = 0.85f;
        const float maxSpeedX  = isDashing ? 320.0f : 200.0f;

        // Gravity (only when airborne)
        if (!onGround) vy -= gravity * dt;

        // Horizontal friction
        vx *= friction;

        // Clamp speed
        if (vx >  maxSpeedX) vx =  maxSpeedX;
        if (vx < -maxSpeedX) vx = -maxSpeedX;

        // Move
        x += vx * dt;
        y += vy * dt;

        // Direction
        if (vx > 10)  facingRight = true;
        if (vx < -10) facingRight = false;

        // Squash & Stretch timers
        if (squashTimer  > 0) { squashTimer--;  isSquashed  = squashTimer>0; }
        if (stretchTimer > 0) { stretchTimer--; isStretched = stretchTimer>0; }

        // Build composite transform for this frame
        // Scale (squash/stretch) → then translate to world pos
        float sy = isSquashed ? 0.6f : (isStretched ? 1.4f : 1.0f);
        float sx = isSquashed ? 1.3f : (isStretched ? 0.8f : 1.0f);
        if (!facingRight) sx = -sx;   // flip via reflection

        worldTransform = Transform::composite(x, y, 0.0f, sx, sy);
    }

    void jump()  { if (onGround) { vy = 380.0f; onGround = false; } }
    void moveLeft()  { vx -= 60.0f; }
    void moveRight() { vx += 60.0f; }

    // Called when player hits ground — trigger squash
    void land() {
        vy = 0;
        onGround = true;
        isSquashed  = true;
        squashTimer = 8;    // 8 frames of squash
    }

    // Called when sprinting fast — trigger stretch
    void triggerStretch() {
        if (!isSquashed) {
            isStretched  = true;
            stretchTimer = 6;
        }
    }

    // Coin rotation angle (increments each frame)
    float coinAngle = 0.0f;
    void updateCoinAngle(float dt) { coinAngle += 180.0f * dt; }
};
