// ============================================================
//  SKY RUNNER — Main Entry Point
//  main.cpp
//  Ties all 5 members' modules together.
//  Manages GLUT window, keyboard input, and the game loop.
// ============================================================
#include "include/renderer.h"   // Member 1
#include "include/filler.h"     // Member 2
#include "include/transform.h"  // Member 3
#include "include/camera.h"     // Member 4
#include "include/gameloop.h"   // Member 5

#include <GL/glut.h>
#include <ctime>

// ── Global game state ─────────────────────────────────────────
static GameState g_game;

// Keyboard state (true = held)
static bool keyLeft  = false;
static bool keyRight = false;
static bool keyUpArrow = false;
static bool keySpace = false;

// Time tracking for delta-time
static int  g_lastTime = 0;

// ── GLUT Display Callback ─────────────────────────────────────
// Double-buffering: draw to back buffer, then swap.
void display() {
    glClear(GL_COLOR_BUFFER_BIT);   // clear back buffer

    // Set up 2D orthographic projection (pixel coords)
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIN_W, 0, WIN_H);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (g_game.phase == GameState::MENU) {
        // Simple menu screen
        Filler::fillRect(0, 0, WIN_W, WIN_H, {0.1f,0.1f,0.3f});
        // Rotating sun visible on title screen too
        float menuAngle = glutGet(GLUT_ELAPSED_TIME) * 0.045f;
        GameState::drawSun(WIN_W - 70, WIN_H - 70, menuAngle);
        // Title bar (Bresenham lines forming a banner)
        Renderer::bresenhamLine(100, WIN_H/2+60, 700, WIN_H/2+60, GOLD);
        Renderer::bresenhamLine(100, WIN_H/2-10, 700, WIN_H/2-10, GOLD);
        // Prompt circles
        for (int i = 0; i < 5; i++)
            Renderer::filledCircle(200 + i*80, WIN_H/2+25, 6, YELLOW);
        GameState::drawText("SKY RUNNER - PRESS SPACE TO START", 140, WIN_H/2+20, WHITE);
        GameState::drawText("ARROWS = MOVE   SPACE = JUMP   X = DASH", 110, WIN_H/2, SKYBLUE);

    } else if (g_game.phase == GameState::WIN) {
        Filler::fillRect(0, 0, WIN_W, WIN_H, {0.0f, 0.3f, 0.1f});
        GameState::drawText("YOU WIN!  SCORE:", 220, WIN_H/2+20, GOLD);
        GameState::drawNumber(g_game.score, 400, WIN_H/2+20, GOLD);
        GameState::drawText("PRESS R TO RESTART", 220, WIN_H/2, WHITE);

    } else if (g_game.phase == GameState::DEAD) {
        Filler::fillRect(0, 0, WIN_W, WIN_H, {0.3f, 0.0f, 0.0f});
        GameState::drawText("GAME OVER  SCORE:", 220, WIN_H/2+20, RED);
        GameState::drawNumber(g_game.score, 400, WIN_H/2+20, RED);
        GameState::drawText("PRESS R TO RESTART", 220, WIN_H/2, WHITE);

    } else {
        // Main game rendering (all 5 modules active)
        g_game.draw();
    }

    glutSwapBuffers();   // swap front/back buffer — double buffering
}

// ── GLUT Timer Callback — the 60 FPS game loop ───────────────
// Member 5: Frame rate locked at ~60 FPS.
// Delta-time calculated from actual elapsed ms for accurate physics.
void timer(int) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - g_lastTime) / 1000.0f;
    g_lastTime = now;

    // Clamp dt to avoid spiral-of-death on lag spikes
    if (dt > 0.05f) dt = 0.05f;

    if (g_game.phase == GameState::PLAYING) {
        // Apply held keys each frame
        if (keyLeft)  g_game.player.moveLeft();
        if (keyRight) g_game.player.moveRight();
        if (!keyLeft && !keyRight) g_game.player.idle();

        g_game.update(dt);
    }

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);   // schedule next frame (~62.5 FPS)
}

// ── Keyboard callbacks ────────────────────────────────────────
void keyDown(unsigned char key, int, int) {
    if (key == ' ') {
        if (g_game.phase == GameState::MENU) {
            g_game.init();
        } else if (g_game.phase == GameState::PLAYING) {
            // Pillar 1: wall jump takes priority when sliding
            if (g_game.player.isWallSliding)
                g_game.player.wallJump();
            else
                g_game.player.jump();
        }
    }
    if ((key == 'x' || key == 'X') && g_game.phase == GameState::PLAYING) {
        g_game.player.dash();
    }
    if (key == 'r' || key == 'R') {
        if (g_game.phase == GameState::WIN  ||
            g_game.phase == GameState::DEAD) {
            g_game.init();
        }
    }
    if (key == 27) exit(0);  // ESC = quit
}

void specialDown(int key, int, int) {
    if (key == GLUT_KEY_LEFT)  keyLeft  = true;
    if (key == GLUT_KEY_RIGHT) keyRight = true;
    if (key == GLUT_KEY_UP) {
        keyUpArrow = true;
        if (g_game.phase == GameState::PLAYING) {
            if (g_game.player.isWallSliding)
                g_game.player.wallJump();
            else
                g_game.player.jump();
        }
    }
}

void specialUp(int key, int, int) {
    if (key == GLUT_KEY_LEFT)  keyLeft  = false;
    if (key == GLUT_KEY_RIGHT) keyRight = false;
    if (key == GLUT_KEY_UP) {
        keyUpArrow = false;
        // Pillar 1: variable jump height on release
        if (g_game.phase == GameState::PLAYING)
            g_game.player.releaseJump();
    }
}

// ── Pillar 1: Regular key release callback ────────────────
void keyRelease(unsigned char key, int, int) {
    if (key == ' ') {
        keySpace = false;
        if (g_game.phase == GameState::PLAYING)
            g_game.player.releaseJump();
    }
}

// ── Program entry ─────────────────────────────────────────────
int main(int argc, char** argv) {
    glutInit(&argc, argv);

    // Double-buffering flag: GLUT_DOUBLE = front + back buffers
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Sky Runner - CG Project");

    // OpenGL setup
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glPointSize(1.0f);

    // Register GLUT callbacks
    glutDisplayFunc(display);
    glutKeyboardFunc(keyDown);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutKeyboardUpFunc(keyRelease);    // Pillar 1: variable jump height

    g_lastTime = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);   // start game loop

    glutMainLoop();
    return 0;
}
