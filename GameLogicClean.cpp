#ifdef __APPLE__
  #include <GLUT/glut.h>
#else
  #include <GL/glut.h>
#endif

#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>

const int WIN_W  = 900;
const int WIN_H  = 600;
const float UI_W = 100.0f;
const float GX0  = 101.0f;
const float GX1  = 900.0f;
const float PI   = 3.14159265f;

// ---------------------------------------------------------------------------
// Game State
// ---------------------------------------------------------------------------
enum GameState { MENU, PLAYING, LEVEL_COMPLETE, GAME_OVER, VICTORY };
GameState gameState = MENU;

enum Level { EARTH, VENUS, MERCURY, SUN_BOSS };
Level currentLevel = EARTH;

// ---------------------------------------------------------------------------
// Data Structures
// ---------------------------------------------------------------------------
struct Entity {
    float x, y;
    float vx, vy;
    float w, h;
    bool  active;
    int   health;
    int   type;   // 1=earth enemy, 2=venus UFO, 3=mercury UFO, 4=boss
};

struct Bullet {
    float x, y;
    float vx, vy;
    bool  active;
    bool  isEnemy;
    float r, g, b;
};

struct Particle {
    float x, y, vx, vy;
    float life, maxLife;
    float r, g, b, size;
};

// ---------------------------------------------------------------------------
// Game Data
// ---------------------------------------------------------------------------
Entity   player;
Entity   boss;
std::vector<Entity>   enemies;
std::vector<Bullet>   bullets;
std::vector<Particle> particles;

int   score         = 0;
int   colonyHP      = 100;
int   pilotHP       = 100;
int   enemiesKilled = 0;
int   killsNeeded   = 5;
float spawnTimer    = 0.0f;
float spawnInterval = 2.0f;
float gameTime      = 0.0f;
float bulletTimer   = 0.0f;
float droneFireT    = 0.0f;
float bossFireT     = 0.0f;
float levelTransitionTimer = 0.0f;
float warnFlash     = 0.0f;

bool  keys[256]  = {false};
bool  skeys[256] = {false};

// ---------------------------------------------------------------------------
// Utility
// ---------------------------------------------------------------------------
inline float rnd(float lo, float hi) {
    return lo + (hi - lo) * (rand() / (float)RAND_MAX);
}

bool rectHit(float ax, float ay, float aw, float ah,
             float bx, float by, float bw, float bh) {
    return ax < bx+bw && ax+aw > bx && ay < by+bh && ay+ah > by;
}

void spawnParticles(float x, float y, int n, float r, float g, float b) {
    for (int i = 0; i < n; i++) {
        float ang = rnd(0, 2*PI);
        float spd = rnd(0.5f, 4.5f);
        Particle p;
        p.x = x; p.y = y;
        p.vx = cosf(ang)*spd; p.vy = sinf(ang)*spd;
        p.r = r; p.g = g; p.b = b;
        p.maxLife = p.life = rnd(0.3f, 1.4f);
        p.size = rnd(2.0f, 6.0f);
        particles.push_back(p);
    }
}

// ---------------------------------------------------------------------------
// Level Info Helpers
// ---------------------------------------------------------------------------
std::string getLevelName() {
    switch(currentLevel) {
        case EARTH:    return "EARTH SKIES";
        case VENUS:    return "VENUS ASSAULT";
        case MERCURY:  return "MERCURY STRIKE";
        case SUN_BOSS: return "SUN TITAN BOSS";
        default:       return "UNKNOWN";
    }
}

void getLevelColors(float& r, float& g, float& b) {
    switch(currentLevel) {
        case EARTH:
            r = 0.3f; g = 0.7f; b = 1.0f;   // sky blue
            break;
        case VENUS:
            r = 0.9f; g = 0.7f; b = 0.3f;   // yellow-orange
            break;
        case MERCURY:
            r = 0.6f; g = 0.6f; b = 0.65f;  // gray-silver
            break;
        case SUN_BOSS:
            r = 1.0f; g = 0.3f; b = 0.0f;   // red-orange
            break;
    }
}

// ---------------------------------------------------------------------------
// BACKGROUND FUNCTIONS
// Each function draws the full background for its level.
// Replace the bodies with your own art / image logic.
// ---------------------------------------------------------------------------

void drawEarthBackground() {
    // TODO: Draw Earth sky background (daytime sky, clouds, horizon, etc.)
    // Placeholder: gradient sky
    glBegin(GL_QUADS);
        glColor3f(0.35f, 0.65f, 1.0f);   // top sky
        glVertex2f(GX0, WIN_H);
        glVertex2f(WIN_W, WIN_H);
        glColor3f(0.65f, 0.85f, 1.0f);   // horizon
        glVertex2f(WIN_W, 0);
        glVertex2f(GX0, 0);
    glEnd();
}

void drawVenusBackground() {
    // TODO: Draw Venus background (thick orange clouds, volcanic terrain, etc.)
    // Placeholder: murky orange-yellow sky
    glBegin(GL_QUADS);
        glColor3f(0.55f, 0.35f, 0.05f);
        glVertex2f(GX0, WIN_H);
        glVertex2f(WIN_W, WIN_H);
        glColor3f(0.75f, 0.55f, 0.10f);
        glVertex2f(WIN_W, 0);
        glVertex2f(GX0, 0);
    glEnd();
}

void drawMercuryBackground() {
    // TODO: Draw Mercury background (barren gray craters, deep space sky, etc.)
    // Placeholder: cold gray sky
    glBegin(GL_QUADS);
        glColor3f(0.08f, 0.10f, 0.14f);
        glVertex2f(GX0, WIN_H);
        glVertex2f(WIN_W, WIN_H);
        glColor3f(0.18f, 0.20f, 0.25f);
        glVertex2f(WIN_W, 0);
        glVertex2f(GX0, 0);
    glEnd();
}

void drawSunBackground() {
    // TODO: Draw Sun/boss background (intense solar flares, lava, corona glow)
    // Placeholder: deep red-orange glow
    glBegin(GL_QUADS);
        glColor3f(0.45f, 0.05f, 0.00f);
        glVertex2f(GX0, WIN_H);
        glVertex2f(WIN_W, WIN_H);
        glColor3f(0.80f, 0.20f, 0.00f);
        glVertex2f(WIN_W, 0);
        glVertex2f(GX0, 0);
    glEnd();
}

// Dispatcher — call this once per frame during PLAYING state
void drawLevelBackground() {
    switch (currentLevel) {
        case EARTH:    drawEarthBackground();    break;
        case VENUS:    drawVenusBackground();    break;
        case MERCURY:  drawMercuryBackground();  break;
        case SUN_BOSS: drawSunBackground();      break;
    }
}

// ---------------------------------------------------------------------------
// Text Helper
// ---------------------------------------------------------------------------
void drawText(float x, float y, const std::string& s,
              void* font = GLUT_BITMAP_HELVETICA_12) {
    glRasterPos2f(x, y);
    for (char c : s) glutBitmapCharacter(font, c);
}

// ---------------------------------------------------------------------------
// Draw: Player Ship
// ---------------------------------------------------------------------------
void drawPlayer(float x, float y) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(1.5f, 1.5f, 1.0f);

    // Main hull
    glColor3f(0.1f, 0.05f, 0.15f);
    glBegin(GL_POLYGON);
        glVertex2f( 30,  0);
        glVertex2f( 18,  6); glVertex2f(  8, 10);
        glVertex2f( -5, 12); glVertex2f(-18,  8);
        glVertex2f(-24,  0); glVertex2f(-18, -8);
        glVertex2f( -5,-12); glVertex2f(  8,-10);
        glVertex2f( 18, -6);
    glEnd();

    // Armor spikes
    glColor3f(0.25f, 0.05f, 0.05f);
    glBegin(GL_TRIANGLES);
        glVertex2f( 10, 10); glVertex2f(  8, 18); glVertex2f(  3, 11);
        glVertex2f(  0, 12); glVertex2f( -4, 22); glVertex2f( -6, 11);
        glVertex2f(-10, 12); glVertex2f(-15, 20); glVertex2f(-14,  9);
        glVertex2f( 10,-10); glVertex2f(  8,-18); glVertex2f(  3,-11);
        glVertex2f(  0,-12); glVertex2f( -4,-22); glVertex2f( -6,-11);
        glVertex2f(-10,-12); glVertex2f(-15,-20); glVertex2f(-14, -9);
    glEnd();

    // Top wing
    glColor3f(0.35f, 0.05f, 0.05f);
    glBegin(GL_QUADS);
        glVertex2f( -5, 10); glVertex2f(-20, 28);
        glVertex2f(-28, 20); glVertex2f(-12,  9);
        glVertex2f(-12,  9); glVertex2f(-22, 18);
        glVertex2f(-26, 12); glVertex2f(-16,  8);
    glEnd();

    // Bottom wing
    glBegin(GL_QUADS);
        glVertex2f( -5,-10); glVertex2f(-20,-28);
        glVertex2f(-28,-20); glVertex2f(-12, -9);
        glVertex2f(-12, -9); glVertex2f(-22,-18);
        glVertex2f(-26,-12); glVertex2f(-16, -8);
    glEnd();

    // Mandibles
    glColor3f(0.45f, 0.05f, 0.05f);
    glBegin(GL_TRIANGLES);
        glVertex2f(22,  3); glVertex2f(34, 12); glVertex2f(28,  2);
        glVertex2f(22, -3); glVertex2f(34,-12); glVertex2f(28, -2);
        glVertex2f(18,  4); glVertex2f(26,  8); glVertex2f(20,  3);
        glVertex2f(18, -4); glVertex2f(26, -8); glVertex2f(20, -3);
    glEnd();

    // Cockpit / evil eye
    glColor3f(1.0f, 0.1f, 0.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f(18,  0); glVertex2f( 8,  5); glVertex2f( 8, -5);
    glEnd();
    glColor3f(1.0f, 0.6f, 0.1f);
    glBegin(GL_TRIANGLES);
        glVertex2f(15,  0); glVertex2f(10,  2); glVertex2f(10, -2);
    glEnd();

    // Engine exhaust
    glColor3f(0.8f, 0.2f, 0.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-22,  6); glVertex2f(-38,  2); glVertex2f(-22, -6);
    glEnd();
    glColor3f(1.0f, 0.4f, 0.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-22,  4); glVertex2f(-34,  0); glVertex2f(-22, -4);
    glEnd();
    glColor3f(1.0f, 0.9f, 0.6f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-22,  2); glVertex2f(-28,  0); glVertex2f(-22, -2);
    glEnd();

    // Fire aura
    float fireAngles[] = {0,45,90,135,180,225,270,315};
    float radius = 38.0f;
    for (int i = 0; i < 8; i++) {
        float rad = fireAngles[i] * PI / 180.0f;
        float cx = cosf(rad)*radius, cy = sinf(rad)*radius;
        float dx = cosf(rad),        dy = sinf(rad);

        glColor3f(1.0f, 0.4f, 0.0f);
        glBegin(GL_TRIANGLES);
            glVertex2f(cx, cy);
            glVertex2f(cx+dx*15.0f, cy+dy*8.0f);
            glVertex2f(cx+dx*12.0f-dy*5.0f, cy+dy*6.0f+dx*5.0f);
            glVertex2f(cx+dx*12.0f+dy*5.0f, cy+dy*6.0f-dx*5.0f);
        glEnd();
        glColor3f(1.0f, 0.8f, 0.2f);
        glBegin(GL_TRIANGLES);
            glVertex2f(cx, cy);
            glVertex2f(cx+dx*10.0f, cy+dy*5.0f);
            glVertex2f(cx+dx*8.0f-dy*3.0f, cy+dy*4.0f+dx*3.0f);
            glVertex2f(cx+dx*8.0f+dy*3.0f, cy+dy*4.0f-dx*3.0f);
        glEnd();
    }

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// Draw: Earth Enemy (fighter jet)
// ---------------------------------------------------------------------------
void drawEarthEnemy(float x, float y, float /*t*/) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    // Mirror facing left
    glScalef(-1.0f, 1.0f, 1.0f);

    // Fuselage
    glColor3f(0.20f, 0.35f, 0.20f);
    glBegin(GL_POLYGON);
        glVertex2f( 24,  0);
        glVertex2f( 12,  4);
        glVertex2f( -8,  5);
        glVertex2f(-18,  4);
        glVertex2f(-22,  0);
        glVertex2f(-18, -4);
        glVertex2f( -8, -5);
        glVertex2f( 12, -4);
    glEnd();

    // Delta wings
    glColor3f(0.15f, 0.28f, 0.15f);
    glBegin(GL_TRIANGLES);
        glVertex2f(  0,  5); glVertex2f(-16, 22); glVertex2f(-18,  5);
        glVertex2f(  0, -5); glVertex2f(-16,-22); glVertex2f(-18, -5);
    glEnd();

    // Tail fins
    glColor3f(0.18f, 0.30f, 0.18f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-16,  4); glVertex2f(-22, 12); glVertex2f(-22,  4);
        glVertex2f(-16, -4); glVertex2f(-22,-12); glVertex2f(-22, -4);
    glEnd();

    // Cockpit canopy
    glColor3f(0.5f, 0.8f, 1.0f);
    glBegin(GL_POLYGON);
        glVertex2f( 16, 0);
        glVertex2f( 10, 3);
        glVertex2f(  4, 3);
        glVertex2f(  4,-3);
        glVertex2f( 10,-3);
    glEnd();

    // Engine glow
    glColor3f(1.0f, 0.6f, 0.1f);
    glBegin(GL_TRIANGLES);
        glVertex2f(-22,  3); glVertex2f(-30,  0); glVertex2f(-22, -3);
    glEnd();

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// Draw: Venus UFO
// ---------------------------------------------------------------------------
void drawVenusUFO(float x, float y, float t) {
    glPushMatrix();
    float wobbleX = sinf(t * 2.3f) * 2.0f;
    float wobbleY = sinf(t * 2.7f) * 4.0f;
    glTranslatef(x + wobbleX, y + wobbleY + sinf(t * 3.0f)*5.0f, 0);
    glScalef(1.8f, 1.8f, 1.0f);

    // Main saucer body
    glColor3f(0.25f, 0.15f, 0.10f);
    glBegin(GL_POLYGON);
        glVertex2f( 30,  2); glVertex2f( 28,  6); glVertex2f( 22,  9);
        glVertex2f( 14, 12); glVertex2f(  4, 13); glVertex2f( -6, 12);
        glVertex2f(-16, 10); glVertex2f(-25,  6); glVertex2f(-31,  1);
        glVertex2f(-30, -3); glVertex2f(-26, -8); glVertex2f(-18,-11);
        glVertex2f( -8,-13); glVertex2f(  4,-13); glVertex2f( 14,-11);
        glVertex2f( 24, -7); glVertex2f( 29, -2);
    glEnd();

    // Armor spikes
    glColor3f(0.45f, 0.10f, 0.05f);
    glBegin(GL_TRIANGLES);
        glVertex2f( 10, 12); glVertex2f(  5, 20); glVertex2f(  0, 12);
        glVertex2f( -5, 12); glVertex2f(-12, 21); glVertex2f(-10, 11);
        glVertex2f(-18,  9); glVertex2f(-24, 16); glVertex2f(-20,  8);
        glVertex2f( 10,-12); glVertex2f(  4,-21); glVertex2f(  0,-12);
        glVertex2f( -8,-12); glVertex2f(-14,-22); glVertex2f(-10,-11);
        glVertex2f(-20, -8); glVertex2f(-26,-15); glVertex2f(-22, -7);
    glEnd();

    // Top dome
    glColor3f(0.30f, 0.20f, 0.15f);
    glBegin(GL_POLYGON);
        glVertex2f( -8, 13); glVertex2f( -3, 17); glVertex2f(  2, 19);
        glVertex2f(  8, 18); glVertex2f( 12, 15); glVertex2f( 14, 11);
        glVertex2f(  9, 12); glVertex2f(  2, 12); glVertex2f( -5, 12);
        glVertex2f(-10, 12);
    glEnd();

    // Evil eye
    glColor3f(1.0f, 0.2f, 0.1f);
    glBegin(GL_TRIANGLES);
        glVertex2f(  2, 15); glVertex2f( -4, 12); glVertex2f(  8, 12);
    glEnd();
    glColor3f(1.0f, 0.7f, 0.1f);
    glBegin(GL_TRIANGLES);
        glVertex2f(  2, 14); glVertex2f(  0, 12); glVertex2f(  4, 12);
    glEnd();

    // Cannon
    glColor3f(0.4f, 0.15f, 0.0f);
    glBegin(GL_QUADS);
        glVertex2f( -3,-13); glVertex2f(  3,-13);
        glVertex2f(  2,-22); glVertex2f( -2,-22);
    glEnd();
    glColor3f(1.0f, 0.3f, 0.0f);
    glBegin(GL_TRIANGLES);
        glVertex2f( -2,-22); glVertex2f(  2,-22); glVertex2f(  0,-28);
    glEnd();

    // Tentacles
    glColor3f(0.5f, 0.1f, 0.1f);
    glBegin(GL_LINE_STRIP);
        glVertex2f(-10,-12); glVertex2f(-16,-18); glVertex2f(-14,-22); glVertex2f(-20,-26);
    glEnd();
    glBegin(GL_LINE_STRIP);
        glVertex2f( 12,-12); glVertex2f( 18,-19); glVertex2f( 15,-24); glVertex2f( 22,-28);
    glEnd();

    // Blinking war lights
    for (int i = 0; i < 12; i++) {
        float angle = i * 30.0f + t * 80.0f;
        float rad = angle * PI / 180.0f;
        float rX = cosf(rad) * 28.0f, rY = sinf(rad) * 28.0f;
        if (fmodf(t * 5.0f + i, 3.0f) < 1.5f)
            glColor3f(1.0f, 0.2f, 0.1f);
        else
            glColor3f(0.9f, 0.5f, 0.0f);
        glPointSize(6.0f);
        glBegin(GL_POINTS); glVertex2f(rX, rY); glEnd();
    }

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// Draw: Mercury UFO
// ---------------------------------------------------------------------------
void drawMercuryUFO(float x, float y, float t) {
    glPushMatrix();
    glTranslatef(x, y + sinf(t * 2.5f)*4.0f, 0);

    // Metallic body
    glColor3f(0.5f, 0.52f, 0.55f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 24; i++) {
        float a = i * 15.0f * PI / 180.0f;
        glVertex2f(cosf(a)*25, sinf(a)*10);
    }
    glEnd();

    // Central weapon core
    glColor3f(0.3f, 0.35f, 0.4f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 16; i++) {
        float a = i * 22.5f * PI / 180.0f;
        glVertex2f(cosf(a)*15, sinf(a)*15);
    }
    glEnd();

    // Glowing core
    glColor3f(0.6f, 0.7f, 0.9f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 12; i++) {
        float a = i * 30.0f * PI / 180.0f;
        glVertex2f(cosf(a)*8, sinf(a)*8);
    }
    glEnd();

    // Rotating energy rings
    for (int ring = 0; ring < 2; ring++) {
        glColor3f(0.4f, 0.5f, 0.7f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 16; i++) {
            float a = (i * 22.5f + t * 45.0f * (ring+1)) * PI / 180.0f;
            float r = 18.0f + ring * 4.0f;
            glVertex2f(cosf(a)*r, sinf(a)*r * 0.4f);
        }
        glEnd();
        glLineWidth(1.0f);
    }

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// Draw: Sun Boss
// ---------------------------------------------------------------------------
void drawSunBoss(float x, float y, float t) {
    glPushMatrix();
    glTranslatef(x, y, 0);

    // Pulsing aura
    float pulse = 0.8f + 0.2f * sinf(t * 2.0f);
    glColor3f(1.0f*pulse, 0.2f*pulse, 0.0f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 32; i++) {
        float a = i * 11.25f * PI / 180.0f;
        float r = 65.0f + sinf(t * 3.0f + i * 0.5f) * 8.0f;
        glVertex2f(cosf(a)*r, sinf(a)*r);
    }
    glEnd();

    // Molten core
    glColor3f(0.95f, 0.35f, 0.05f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 24; i++) {
        float a = i * 15.0f * PI / 180.0f;
        glVertex2f(cosf(a)*50, sinf(a)*50);
    }
    glEnd();

    // Inner lava
    glColor3f(1.0f, 0.7f, 0.1f);
    glBegin(GL_POLYGON);
    for (int i = 0; i < 20; i++) {
        float a = i * 18.0f * PI / 180.0f;
        float r = 30.0f + sinf(t * 4.0f + i) * 3.0f;
        glVertex2f(cosf(a)*r, sinf(a)*r);
    }
    glEnd();

    // Rotating fire spikes
    for (int i = 0; i < 8; i++) {
        float a = (i * 45.0f + t * 30.0f) * PI / 180.0f;
        glColor3f(1.0f, 0.4f, 0.0f);
        glBegin(GL_TRIANGLES);
            glVertex2f(cosf(a)*50, sinf(a)*50);
            glVertex2f(cosf(a+0.2f)*70, sinf(a+0.2f)*70);
            glVertex2f(cosf(a-0.2f)*70, sinf(a-0.2f)*70);
        glEnd();
        glColor3f(1.0f, 0.9f, 0.3f);
        glPointSize(5.0f);
        glBegin(GL_POINTS);
            glVertex2f(cosf(a)*72, sinf(a)*72);
        glEnd();
    }

    // Eyes
    float eyeGlow = 0.5f + 0.5f * sinf(t * 5.0f);
    glColor3f(eyeGlow, eyeGlow * 0.2f, 0.0f);
    glPointSize(8.0f);
    glBegin(GL_POINTS);
        glVertex2f(-15, 10);
        glVertex2f( 15, 10);
    glEnd();

    // Boss health bar
    glColor3f(0.08f, 0.08f, 0.08f);
    glBegin(GL_QUADS);
        glVertex2f(-50,-70); glVertex2f(50,-70);
        glVertex2f(50,-63);  glVertex2f(-50,-63);
    glEnd();
    glColor3f(1.0f, 0.3f, 0.0f);
    float hw = 100.0f * (boss.health / 100.0f);
    glBegin(GL_QUADS);
        glVertex2f(-50,-70); glVertex2f(-50+hw,-70);
        glVertex2f(-50+hw,-63); glVertex2f(-50,-63);
    glEnd();

    glPopMatrix();
}

// ---------------------------------------------------------------------------
// Draw: Particles
// ---------------------------------------------------------------------------
void drawParticles() {
    for (auto& p : particles) {
        if (p.life <= 0) continue;
        float a = p.life / p.maxLife;
        glColor3f(p.r*a, p.g*a, p.b*a);
        glPointSize(p.size * a);
        glBegin(GL_POINTS);
            glVertex2f(p.x, p.y);
        glEnd();
    }
}

// ---------------------------------------------------------------------------
// Draw: UI Side Panel
// ---------------------------------------------------------------------------
void drawUI() {
    // Panel background
    glColor3f(0.04f, 0.07f, 0.11f);
    glBegin(GL_QUADS);
        glVertex2f(0,0); glVertex2f(UI_W,0);
        glVertex2f(UI_W,WIN_H); glVertex2f(0,WIN_H);
    glEnd();

    // Border
    glColor3f(0.18f, 0.45f, 0.80f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
        glVertex2f(UI_W,0); glVertex2f(UI_W,WIN_H);
    glEnd();
    glLineWidth(1.0f);

    auto divider = [](float y) {
        glColor3f(0.14f, 0.25f, 0.40f);
        glBegin(GL_LINES);
            glVertex2f(5,y); glVertex2f(UI_W-5,y);
        glEnd();
    };

    // Colony header
    glColor3f(0.30f, 0.68f, 1.0f);
    drawText(8, WIN_H-18, "SECTOR 7", GLUT_BITMAP_HELVETICA_12);
    glColor3f(0.20f, 0.50f, 0.80f);
    drawText(14, WIN_H-32, "COLONY", GLUT_BITMAP_HELVETICA_12);
    divider(WIN_H-40);

    // Level info
    float r, g, b;
    getLevelColors(r, g, b);
    glColor3f(r, g, b);
    drawText(12, WIN_H-58, "LEVEL", GLUT_BITMAP_HELVETICA_10);
    std::string lvlName = getLevelName();
    drawText(5, WIN_H-75, lvlName.substr(0, 10), GLUT_BITMAP_HELVETICA_10);

    if (currentLevel != SUN_BOSS) {
        std::ostringstream ss;
        ss << enemiesKilled << "/" << killsNeeded;
        glColor3f(1.0f, 0.90f, 0.25f);
        drawText(18, WIN_H-92, ss.str(), GLUT_BITMAP_HELVETICA_12);
    }
    divider(WIN_H-100);

    // Score
    glColor3f(0.92f, 0.72f, 0.10f);
    drawText(8, WIN_H-118, "SCRAP", GLUT_BITMAP_HELVETICA_12);
    {
        std::ostringstream ss; ss << score;
        glColor3f(1.0f, 0.90f, 0.25f);
        drawText(8, WIN_H-140, ss.str(), GLUT_BITMAP_HELVETICA_18);
    }
    divider(WIN_H-152);

    // Colony integrity
    glColor3f(0.95f, 0.28f, 0.10f);
    drawText(5, WIN_H-168, "COLONY",    GLUT_BITMAP_HELVETICA_12);
    drawText(3, WIN_H-182, "INTEGRITY", GLUT_BITMAP_HELVETICA_10);
    glColor3f(0.18f, 0.04f, 0.04f);
    glBegin(GL_QUADS);
        glVertex2f(5, WIN_H-222); glVertex2f(UI_W-5, WIN_H-222);
        glVertex2f(UI_W-5, WIN_H-195); glVertex2f(5, WIN_H-195);
    glEnd();
    {
        float cPct = colonyHP / 100.0f;
        glColor3f(0.1f+(1-cPct)*0.9f, cPct*0.8f, 0.1f);
        glBegin(GL_QUADS);
            glVertex2f(5, WIN_H-222);
            glVertex2f(5+(UI_W-10)*cPct, WIN_H-222);
            glVertex2f(5+(UI_W-10)*cPct, WIN_H-195);
            glVertex2f(5, WIN_H-195);
        glEnd();
        std::ostringstream ss; ss << colonyHP << "%";
        glColor3f(1.0f,1.0f,1.0f);
        drawText(30, WIN_H-212, ss.str(), GLUT_BITMAP_HELVETICA_10);
    }
    divider(WIN_H-228);

    // Pilot HP
    glColor3f(0.28f, 0.90f, 0.30f);
    drawText(14, WIN_H-244, "PILOT", GLUT_BITMAP_HELVETICA_12);
    glColor3f(0.06f, 0.14f, 0.06f);
    glBegin(GL_QUADS);
        glVertex2f(5, WIN_H-278); glVertex2f(UI_W-5, WIN_H-278);
        glVertex2f(UI_W-5, WIN_H-256); glVertex2f(5, WIN_H-256);
    glEnd();
    {
        float pPct = pilotHP / 100.0f;
        glColor3f(0.10f, 0.82f, 0.22f);
        glBegin(GL_QUADS);
            glVertex2f(5, WIN_H-278);
            glVertex2f(5+(UI_W-10)*pPct, WIN_H-278);
            glVertex2f(5+(UI_W-10)*pPct, WIN_H-256);
            glVertex2f(5, WIN_H-256);
        glEnd();
        std::ostringstream ss; ss << pilotHP << "%";
        glColor3f(1.0f,1.0f,1.0f);
        drawText(30, WIN_H-271, ss.str(), GLUT_BITMAP_HELVETICA_10);
    }
    divider(WIN_H-285);

    // Hostile count
    int activeEnemies = 0;
    for (auto& e : enemies) if (e.active) activeEnemies++;
    if (boss.active) activeEnemies++;

    glColor3f(0.85f, 0.38f, 0.10f);
    drawText(5, WIN_H-302, "HOSTILES", GLUT_BITMAP_HELVETICA_12);
    {
        std::ostringstream ss; ss << activeEnemies;
        glColor3f(1.0f, 0.50f, 0.10f);
        drawText(35, WIN_H-325, ss.str(), GLUT_BITMAP_HELVETICA_18);
    }

    // Controls
    glColor3f(0.25f, 0.35f, 0.45f);
    drawText(5,  80, "WASD /",     GLUT_BITMAP_HELVETICA_10);
    drawText(5,  67, "ARROWS",     GLUT_BITMAP_HELVETICA_10);
    drawText(5,  54, "= Move",     GLUT_BITMAP_HELVETICA_10);
    drawText(5,  38, "SPACE",      GLUT_BITMAP_HELVETICA_10);
    drawText(5,  25, "= Fire",     GLUT_BITMAP_HELVETICA_10);
    drawText(5,   9, "ESC = Quit", GLUT_BITMAP_HELVETICA_10);
}

// ---------------------------------------------------------------------------
// Draw: HUD Overlay (warning flash)
// ---------------------------------------------------------------------------
void drawHUD() {
    if (colonyHP <= 30) {
        warnFlash += 0.16f;
        if (sinf(warnFlash) > 0) {
            glColor3f(0.85f, 0.0f, 0.0f);
            glLineWidth(3.5f);
            glBegin(GL_LINE_LOOP);
                glVertex2f(GX0+4,   4);
                glVertex2f(WIN_W-4, 4);
                glVertex2f(WIN_W-4, WIN_H-4);
                glVertex2f(GX0+4,   WIN_H-4);
            glEnd();
            glLineWidth(1.0f);
            glColor3f(1.0f, 0.15f, 0.15f);
            drawText(WIN_W/2-75, WIN_H-26, "!! COLONY CRITICAL !!", GLUT_BITMAP_HELVETICA_12);
        }
    }
}

// ---------------------------------------------------------------------------
// Init / Reset
// ---------------------------------------------------------------------------
void initGame() {
    srand((unsigned)time(nullptr));

    player = {160.f, WIN_H/2.f, 0,0, 42.f,22.f, true, 100, 0};
    boss.active = false;

    enemies.clear(); bullets.clear(); particles.clear();

    score = 0; colonyHP = 100; pilotHP = 100;
    enemiesKilled = 0;
    spawnTimer = 0; spawnInterval = 2.0f;
    gameTime = 0; bulletTimer = 0; droneFireT = 0; bossFireT = 0;
    levelTransitionTimer = 0; warnFlash = 0;

    currentLevel  = EARTH;
    killsNeeded   = 5;
}

// ---------------------------------------------------------------------------
// Advance Level
// ---------------------------------------------------------------------------
void advanceLevel() {
    enemiesKilled = 0;
    enemies.clear();
    bullets.clear();

    if (currentLevel == EARTH) {
        currentLevel  = VENUS;
        killsNeeded   = 5;
        spawnInterval = 1.8f;
    } else if (currentLevel == VENUS) {
        currentLevel  = MERCURY;
        killsNeeded   = 6;
        spawnInterval = 1.5f;
    } else if (currentLevel == MERCURY) {
        currentLevel = SUN_BOSS;
        boss.active  = true;
        boss.type    = 4;
        boss.x       = WIN_W - 120;
        boss.y       = WIN_H / 2;
        boss.vx      = 0;
        boss.vy      = 1.2f;
        boss.w       = 100;
        boss.h       = 100;
        boss.health  = 40;
    }
}

// ---------------------------------------------------------------------------
// Spawn Enemy
// ---------------------------------------------------------------------------
void spawnEnemy() {
    Entity e;
    e.active = true;
    e.x = WIN_W + 20.0f;
    e.y = rnd(60, WIN_H-60);

    if (currentLevel == EARTH) {
        e.type   = 1;
        e.vx     = -(2.0f + score / 900.0f);
        e.vy     = rnd(-0.5f, 0.5f);
        e.w      = 40.0f;
        e.h      = 20.0f;
        e.health = 2;
    } else if (currentLevel == VENUS) {
        e.type   = 2;
        e.vx     = -(2.2f + score / 800.0f);
        e.vy     = rnd(-0.6f, 0.6f);
        e.w      = 44.0f;
        e.h      = 28.0f;
        e.health = 2;
    } else if (currentLevel == MERCURY) {
        e.type   = 3;
        e.vx     = -(2.0f + score / 700.0f);
        e.vy     = rnd(-0.5f, 0.5f);
        e.w      = 50.0f;
        e.h      = 30.0f;
        e.health = 3;
    }
    enemies.push_back(e);
}

// ---------------------------------------------------------------------------
// Update (timer callback ~60 fps)
// ---------------------------------------------------------------------------
void update(int) {
    glutTimerFunc(16, update, 0);
    if (gameState != PLAYING && gameState != LEVEL_COMPLETE) return;

    const float dt = 0.016f;
    gameTime      += dt;
    bulletTimer   += dt;
    droneFireT    += dt;
    bossFireT     += dt;
    spawnTimer    += dt;

    // Level transition delay
    if (gameState == LEVEL_COMPLETE) {
        levelTransitionTimer += dt;
        if (levelTransitionTimer > 3.0f) {
            advanceLevel();
            gameState = PLAYING;
            levelTransitionTimer = 0;
        }
        return;
    }

    // --- Player Movement ---
    float spd = 5.5f;
    if (keys['w'] || keys['W'] || skeys[GLUT_KEY_UP])    player.y += spd;
    if (keys['s'] || keys['S'] || skeys[GLUT_KEY_DOWN])  player.y -= spd;
    if (keys['a'] || keys['A'] || skeys[GLUT_KEY_LEFT])  player.x -= spd;
    if (keys['d'] || keys['D'] || skeys[GLUT_KEY_RIGHT]) player.x += spd;

    player.x = std::max(GX0+24, std::min(player.x, GX1-24));
    player.y = std::max(32.0f,  std::min(player.y, (float)WIN_H-32));

    // --- Player Fire ---
    if (keys[' '] && bulletTimer > 0.13f) {
        bulletTimer = 0;
        Bullet b;
        b.x = player.x+27; b.y = player.y;
        b.vx = 13.0f; b.vy = 0;
        b.active = true; b.isEnemy = false;
        b.r = 0.3f; b.g = 0.9f; b.b = 1.0f;
        bullets.push_back(b);
    }

    // --- Spawn enemies (not during boss fight) ---
    if (currentLevel != SUN_BOSS) {
        if (spawnTimer > spawnInterval) {
            spawnTimer = 0;
            spawnEnemy();
        }
    }

    // --- Boss Update ---
    if (boss.active) {
        boss.y += boss.vy;
        if (boss.y < 100 || boss.y > WIN_H-100) boss.vy = -boss.vy;

        if (bossFireT > 0.6f) {
            bossFireT = 0;
            for (int i = -1; i <= 1; i++) {
                float dx = player.x - boss.x;
                float dy = player.y - boss.y + i * 60;
                float len = sqrtf(dx*dx + dy*dy);
                if (len > 0) {
                    Bullet b;
                    b.x = boss.x - 30;
                    b.y = boss.y + i * 20;
                    b.vx = (dx/len) * 5.5f;
                    b.vy = (dy/len) * 5.5f;
                    b.active = true; b.isEnemy = true;
                    b.r = 1.0f; b.g = 0.35f; b.b = 0.0f;
                    bullets.push_back(b);
                }
            }
        }
    }

    // --- Enemy Update ---
    for (auto& e : enemies) {
        if (!e.active) continue;
        e.x += e.vx;
        e.y += e.vy;

        // Mercury UFOs fire plasma
        if (e.type == 3 && droneFireT > 1.2f) {
            droneFireT = 0;
            float dx = player.x - e.x, dy = player.y - e.y;
            float len = sqrtf(dx*dx + dy*dy);
            if (len > 0 && e.x > GX0) {
                Bullet b;
                b.x = e.x-12; b.y = e.y;
                b.vx = (dx/len)*4.5f; b.vy = (dy/len)*4.5f;
                b.active = true; b.isEnemy = true;
                b.r = 0.6f; b.g = 0.7f; b.b = 0.9f;
                bullets.push_back(b);
            }
        }

        // Earth jets fire missiles
        if (e.type == 1 && droneFireT > 1.5f) {
            droneFireT = 0;
            float dx = player.x - e.x, dy = player.y - e.y;
            float len = sqrtf(dx*dx + dy*dy);
            if (len > 0 && e.x > GX0) {
                Bullet b;
                b.x = e.x-15; b.y = e.y;
                b.vx = (dx/len)*5.0f; b.vy = (dy/len)*5.0f;
                b.active = true; b.isEnemy = true;
                b.r = 1.0f; b.g = 0.8f; b.b = 0.2f;
                bullets.push_back(b);
            }
        }

        if (e.y < 32 || e.y > WIN_H-32) e.vy = -e.vy;

        // Reached left wall → damages colony
        if (e.x < UI_W) {
            e.active = false;
            colonyHP -= 12;
            spawnParticles(UI_W, e.y, 24, 1.0f, 0.3f, 0.0f);
            if (colonyHP <= 0) { colonyHP = 0; gameState = GAME_OVER; }
        }
    }

    // --- Bullet Update + Collision ---
    for (auto& b : bullets) {
        if (!b.active) continue;
        b.x += b.vx; b.y += b.vy;

        if (b.x > WIN_W || b.x < GX0 || b.y < 0 || b.y > WIN_H) {
            b.active = false; continue;
        }

        if (b.isEnemy) {
            if (rectHit(b.x-5, b.y-5, 10, 10,
                        player.x-21, player.y-13, 42, 26)) {
                b.active = false;
                pilotHP -= 10;
                spawnParticles(player.x, player.y, 12, 0.2f, 0.7f, 1.0f);
                if (pilotHP <= 0) { pilotHP = 0; gameState = GAME_OVER; }
            }
        } else {
            // Hit boss
            if (boss.active && rectHit(b.x-5, b.y-5, 10, 10,
                                       boss.x-50, boss.y-50, 100, 100)) {
                b.active = false;
                boss.health--;
                spawnParticles(b.x, b.y, 15, 1.0f, 0.5f, 0.0f);
                if (boss.health <= 0) {
                    boss.active = false;
                    score += 1000;
                    spawnParticles(boss.x, boss.y, 80, 1.0f, 0.4f, 0.0f);
                    gameState = VICTORY;
                }
            }

            // Hit enemy
            for (auto& e : enemies) {
                if (!e.active) continue;
                if (rectHit(b.x-5, b.y-5, 10, 10,
                            e.x-e.w/2, e.y-e.h/2, e.w, e.h)) {
                    b.active = false;
                    e.health--;
                    spawnParticles(b.x, b.y, 10, 1.0f, 0.65f, 0.15f);
                    if (e.health <= 0) {
                        e.active = false;
                        int pts = (e.type == 3) ? 100 : (e.type == 2) ? 75 : 50;
                        score += pts;
                        enemiesKilled++;
                        spawnParticles(e.x, e.y, 28, 1.0f, 0.48f, 0.0f);

                        if (currentLevel != SUN_BOSS && enemiesKilled >= killsNeeded) {
                            gameState = LEVEL_COMPLETE;
                        }
                    }
                    break;
                }
            }
        }
    }

    // --- Ram collisions ---
    for (auto& e : enemies) {
        if (!e.active) continue;
        if (rectHit(player.x-21, player.y-13, 42, 26,
                    e.x-e.w/2,   e.y-e.h/2,   e.w, e.h)) {
            e.active = false;
            pilotHP -= 10;
            spawnParticles(e.x, e.y, 35, 1.0f, 0.45f, 0.0f);
            if (pilotHP <= 0) { pilotHP = 0; gameState = GAME_OVER; }
        }
    }
    if (boss.active && rectHit(player.x-21, player.y-13, 42, 26,
                               boss.x-50, boss.y-50, 100, 100)) {
        pilotHP -= 30;
        spawnParticles(player.x, player.y, 45, 1.0f, 0.3f, 0.0f);
        if (pilotHP <= 0) { pilotHP = 0; gameState = GAME_OVER; }
    }

    // --- Particle Decay ---
    for (auto& p : particles) {
        p.x += p.vx; p.y += p.vy;
        p.vx *= 0.94f; p.vy *= 0.94f;
        p.life -= dt;
    }

    // --- Cleanup ---
    enemies.erase(  std::remove_if(enemies.begin(),   enemies.end(),
                    [](const Entity&   e){ return !e.active; }), enemies.end());
    bullets.erase(  std::remove_if(bullets.begin(),   bullets.end(),
                    [](const Bullet&   b){ return !b.active; }), bullets.end());
    particles.erase(std::remove_if(particles.begin(), particles.end(),
                    [](const Particle& p){ return p.life <= 0; }), particles.end());

    glutPostRedisplay();
}

// ---------------------------------------------------------------------------
// Display
// ---------------------------------------------------------------------------
void display() {
    glClearColor(0.0f, 0.02f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // ===== MENU =====
    if (gameState == MENU) {
        glColor3f(0.03f, 0.05f, 0.12f);
        glBegin(GL_QUADS);
            glVertex2f(WIN_W/2-250, WIN_H/2+50);
            glVertex2f(WIN_W/2+250, WIN_H/2+50);
            glVertex2f(WIN_W/2+250, WIN_H/2+140);
            glVertex2f(WIN_W/2-250, WIN_H/2+140);
        glEnd();

        glColor3f(0.3f, 0.68f, 1.0f);
        drawText(WIN_W/2-165, WIN_H/2+105, "SECTOR 7 : PLANETARY DEFENSE",
                 GLUT_BITMAP_TIMES_ROMAN_24);

        glColor3f(0.3f, 0.7f, 1.0f);
        drawText(WIN_W/2-95, WIN_H/2+72, "LEVEL 1 - EARTH SKIES",    GLUT_BITMAP_HELVETICA_12);
        glColor3f(0.95f, 0.75f, 0.25f);
        drawText(WIN_W/2-95, WIN_H/2+54, "LEVEL 2 - VENUS ASSAULT",  GLUT_BITMAP_HELVETICA_12);
        glColor3f(0.65f, 0.65f, 0.70f);
        drawText(WIN_W/2-95, WIN_H/2+36, "LEVEL 3 - MERCURY STRIKE", GLUT_BITMAP_HELVETICA_12);
        glColor3f(1.0f, 0.35f, 0.10f);
        drawText(WIN_W/2-95, WIN_H/2+18, "LEVEL 4 - SUN TITAN BOSS", GLUT_BITMAP_HELVETICA_12);

        glColor3f(0.55f, 0.60f, 0.80f);
        drawText(WIN_W/2-170, WIN_H/2-10,
                 "Defend the L-5 Colony from alien UFO invasions!",
                 GLUT_BITMAP_HELVETICA_12);

        glColor3f(1.0f, 1.0f, 1.0f);
        drawText(WIN_W/2-80, WIN_H/2-50,
                 "Press ENTER to launch", GLUT_BITMAP_HELVETICA_18);

        glColor3f(0.35f, 0.55f, 0.75f);
        drawText(WIN_W/2-185, WIN_H/2-85,
                 "WASD / Arrow Keys: Move   |   SPACE: Fire   |   ESC: Quit",
                 GLUT_BITMAP_HELVETICA_12);

        glutSwapBuffers(); return;
    }

    // ===== LEVEL COMPLETE =====
    if (gameState == LEVEL_COMPLETE) {
        glColor3f(0.15f, 0.75f, 0.25f);
        drawText(WIN_W/2-85, WIN_H/2+60, "LEVEL COMPLETE!",
                 GLUT_BITMAP_TIMES_ROMAN_24);

        std::string nextLevel;
        if      (currentLevel == EARTH)   nextLevel = "VENUS ASSAULT";
        else if (currentLevel == VENUS)   nextLevel = "MERCURY STRIKE";
        else if (currentLevel == MERCURY) nextLevel = "SUN TITAN BOSS";

        glColor3f(0.85f, 0.85f, 0.90f);
        drawText(WIN_W/2-80, WIN_H/2+20, "Preparing next wave...", GLUT_BITMAP_HELVETICA_12);
        glColor3f(1.0f, 0.75f, 0.25f);
        drawText(WIN_W/2-60, WIN_H/2-5, nextLevel, GLUT_BITMAP_HELVETICA_18);

        glutSwapBuffers(); return;
    }

    // ===== VICTORY =====
    if (gameState == VICTORY) {
        glColor3f(0.25f, 0.85f, 0.35f);
        drawText(WIN_W/2-110, WIN_H/2+70, "VICTORY!",
                 GLUT_BITMAP_TIMES_ROMAN_24);

        glColor3f(0.75f, 0.85f, 0.95f);
        drawText(WIN_W/2-145, WIN_H/2+30,
                 "You defeated the Sun Titan and saved Sector 7!",
                 GLUT_BITMAP_HELVETICA_12);

        std::ostringstream ss;
        ss << "FINAL SCRAP:  " << score;
        glColor3f(0.95f, 0.75f, 0.10f);
        drawText(WIN_W/2-95, WIN_H/2-10, ss.str(), GLUT_BITMAP_HELVETICA_18);

        glColor3f(0.45f, 0.85f, 0.45f);
        drawText(WIN_W/2-90, WIN_H/2-65,
                 "Press ENTER to play again", GLUT_BITMAP_HELVETICA_18);

        glutSwapBuffers(); return;
    }

    // ===== GAME OVER =====
    if (gameState == GAME_OVER) {
        glColor3f(0.75f, 0.08f, 0.08f);
        drawText(WIN_W/2-90, WIN_H/2+70, "COLONY LOST",
                 GLUT_BITMAP_TIMES_ROMAN_24);

        glColor3f(0.65f, 0.65f, 0.70f);
        drawText(WIN_W/2-125, WIN_H/2+30,
                 "The invasion overwhelmed Sector 7.", GLUT_BITMAP_HELVETICA_12);

        std::ostringstream ss;
        ss << "SCRAP COLLECTED:  " << score;
        glColor3f(0.95f, 0.75f, 0.10f);
        drawText(WIN_W/2-105, WIN_H/2-10, ss.str(), GLUT_BITMAP_HELVETICA_18);

        glColor3f(0.45f, 0.85f, 0.45f);
        drawText(WIN_W/2-90, WIN_H/2-65,
                 "Press ENTER to try again", GLUT_BITMAP_HELVETICA_18);

        glutSwapBuffers(); return;
    }

    // ===== PLAYING =====

    // 1. Draw level-specific background FIRST (full canvas)
    drawLevelBackground();

    // 2. Game objects on top
    drawParticles();

    // 3. Bullets
    for (auto& b : bullets) {
        if (!b.active) continue;
        glColor3f(b.r*0.55f, b.g*0.55f, b.b*0.55f);
        glLineWidth(3.5f);
        glBegin(GL_LINES);
            glVertex2f(b.x, b.y);
            glVertex2f(b.x - b.vx*5, b.y - b.vy*5);
        glEnd();
        glLineWidth(1.0f);
        glColor3f(b.r, b.g, b.b);
        glPointSize(5.5f);
        glBegin(GL_POINTS); glVertex2f(b.x, b.y); glEnd();
    }

    // 4. Enemies
    for (auto& e : enemies) {
        if (!e.active) continue;

        // Draw the correct ship for this level
        if      (e.type == 1) drawEarthEnemy(e.x, e.y, gameTime);
        else if (e.type == 2) drawVenusUFO(e.x, e.y, gameTime);
        else if (e.type == 3) drawMercuryUFO(e.x, e.y, gameTime);

        // Health bar (multi-hit enemies)
        if (e.health > 1) {
            glColor3f(0.08f, 0.08f, 0.08f);
            glBegin(GL_QUADS);
                glVertex2f(e.x-20, e.y-25); glVertex2f(e.x+20, e.y-25);
                glVertex2f(e.x+20, e.y-20); glVertex2f(e.x-20, e.y-20);
            glEnd();
            float r, g, b;
            getLevelColors(r, g, b);
            glColor3f(r, g, b);
            int maxHp = (e.type == 3) ? 3 : 2;
            float hw = 40.0f * (e.health / (float)maxHp);
            glBegin(GL_QUADS);
                glVertex2f(e.x-20,    e.y-25);
                glVertex2f(e.x-20+hw, e.y-25);
                glVertex2f(e.x-20+hw, e.y-20);
                glVertex2f(e.x-20,    e.y-20);
            glEnd();
        }
    }

    // 5. Boss
    if (boss.active) drawSunBoss(boss.x, boss.y, gameTime);

    // 6. Player
    if (player.active) drawPlayer(player.x, player.y);

    // 7. UI panels (always on top)
    drawUI();
    drawHUD();

    glutSwapBuffers();
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------
void keyDown(unsigned char k, int, int) {
    keys[k] = true;
    if (k == 13) {
        if (gameState == MENU || gameState == GAME_OVER || gameState == VICTORY) {
            initGame(); gameState = PLAYING;
        }
    }
    if (k == 27) exit(0);
}
void keyUp(unsigned char k, int, int)     { keys[k]  = false; }
void specialDown(int k, int, int)         { skeys[k] = true;  }
void specialUp(int k, int, int)           { skeys[k] = false; }

// ---------------------------------------------------------------------------
// Reshape
// ---------------------------------------------------------------------------
void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIN_W, 0, WIN_H);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutCreateWindow("SECTOR 7 : PLANETARY DEFENSE");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POINT_SMOOTH);
    glHint(GL_POINT_SMOOTH_HINT, GL_NICEST);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    initGame();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDown);
    glutKeyboardUpFunc(keyUp);
    glutSpecialFunc(specialDown);
    glutSpecialUpFunc(specialUp);
    glutTimerFunc(16, update, 0);

    glutMainLoop();
    return 0;
}
