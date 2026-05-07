#include <GL/glut.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <vector>

// ── Constants ────────────────────────────────────────────────
const int   WINDOW_W       = 800;
const int   WINDOW_H       = 600;
const float BALL_RADIUS    = 0.04f;
const float PADDLE_W       = 0.25f;
const float PADDLE_H       = 0.03f;
const float PADDLE_Y       = -0.85f;
const float PADDLE_SPEED   = 0.06f;
const float BASE_SPEED     = 0.015f;
const float MAX_SPEED      = 0.04f;
const int   TIMER_INTERVAL = 16;
const int   TRAIL_LENGTH   = 20;

// ── Structs ──────────────────────────────────────────────────
struct Vector2 { float x, y; };

struct Particle {
    float x, y;
    float vx, vy;
    float life;      
    float decay;     
    float r, g, b;
};

// ── Game state variables ─────────────────────────────────────
float ballX, ballY;
float ballVelX, ballVelY;
float paddleX;
int   score;
bool  gameOver;

std::vector<Vector2> ballTrail;
std::vector<Particle> particles;

// ── Helper Math / Random ─────────────────────────────────────
float randf(float min, float max) {
    return min + (max - min) * ((float)rand() / RAND_MAX);
}

// ── Forward declarations ─────────────────────────────────────
void initGame();
void spawnParticles(float x, float y, int count, float r, float g, float b, float burstSpeed);
void updateParticles();
void drawParticles();
void drawTrail();
void drawBall();
void drawPaddle();
void drawBackground();
void drawText(float x, float y, const char* text, void* font);
void drawHUD();
void drawGameOver();
void update(int value);
void display();
void keyboard(int key, int x, int y);
void normalKeys(unsigned char key, int x, int y);
void reshape(int w, int h);

// ─────────────────────────────────────────────────────────────
void initGame()
{
    ballX = 0.0f;
    ballY = 0.0f;
    
    ballVelX = randf(-0.015f, 0.015f);
    ballVelY = -BASE_SPEED;

    paddleX   = 0.0f;
    score     = 0;
    gameOver  = false;
    
    ballTrail.clear();
    particles.clear();
}

void spawnParticles(float x, float y, int count, float r, float g, float b, float burstSpeed)
{
    for(int i = 0; i < count; i++) {
        Particle p;
        p.x = x; p.y = y;
        float angle = randf(0.0f, 6.28318f);
        float speed = randf(burstSpeed * 0.2f, burstSpeed);
        p.vx = cosf(angle) * speed;
        p.vy = sinf(angle) * speed;
        p.life = 1.0f;
        p.decay = randf(0.02f, 0.05f);
        p.r = r; p.g = g; p.b = b;
        particles.push_back(p);
    }
}

void updateParticles()
{
    for(size_t i = 0; i < particles.size(); ) {
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].vy -= 0.0005f; // Gravity for particles
        particles[i].life -= particles[i].decay;
        
        if(particles[i].life <= 0.0f) {
            particles.erase(particles.begin() + i);
        } else {
            i++;
        }
    }
}

void drawParticles()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE); // Additive blending for glowing sparks
    
    glBegin(GL_QUADS);
    for(size_t i = 0; i < particles.size(); i++) {
        Particle& p = particles[i];
        glColor4f(p.r, p.g, p.b, p.life);
        float s = 0.01f * p.life; // Size shrinks as it dies
        glVertex2f(p.x - s, p.y - s);
        glVertex2f(p.x + s, p.y - s);
        glVertex2f(p.x + s, p.y + s);
        glVertex2f(p.x - s, p.y + s);
    }
    glEnd();
    glDisable(GL_BLEND);
}

void drawTrail()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    for(size_t i = 0; i < ballTrail.size(); i++) {
        float alpha = (float)(i + 1) / ballTrail.size() * 0.4f; // Older trail points are more transparent
        float size = BALL_RADIUS * ((float)(i + 1) / ballTrail.size()); // Older points are smaller
        
        glColor4f(0.0f, 1.0f, 0.8f, alpha); // Cyan neon trail
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(ballTrail[i].x, ballTrail[i].y);
        for(int j = 0; j <= 15; j++) {
            float angle = 2.0f * 3.14159f * j / 15.0f;
            glVertex2f(ballTrail[i].x + size * cosf(angle), ballTrail[i].y + size * sinf(angle));
        }
        glEnd();
    }
    glDisable(GL_BLEND);
}

void drawBall()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Outer Glow
    glColor4f(0.2f, 1.0f, 0.4f, 0.3f); 
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(ballX, ballY);
        for (int i = 0; i <= 30; ++i) {
            float angle = 2.0f * 3.14159f * i / 30.0f;
            glVertex2f(ballX + BALL_RADIUS * 1.5f * cosf(angle), ballY + BALL_RADIUS * 1.5f * sinf(angle));
        }
    glEnd();

    // Solid Core
    glColor4f(0.8f, 1.0f, 0.8f, 1.0f);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(ballX, ballY);
        for (int i = 0; i <= 30; ++i) {
            float angle = 2.0f * 3.14159f * i / 30.0f;
            glVertex2f(ballX + BALL_RADIUS * cosf(angle), ballY + BALL_RADIUS * sinf(angle));
        }
    glEnd();
    glDisable(GL_BLEND);
}

void drawPaddle()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Paddle Outer Glow
    glColor4f(1.0f, 0.3f, 0.1f, 0.4f);
    glBegin(GL_POLYGON);
        glVertex2f(paddleX - PADDLE_W - 0.02f, PADDLE_Y - PADDLE_H - 0.02f);
        glVertex2f(paddleX + PADDLE_W + 0.02f, PADDLE_Y - PADDLE_H - 0.02f);
        glVertex2f(paddleX + PADDLE_W + 0.02f, PADDLE_Y + PADDLE_H + 0.02f);
        glVertex2f(paddleX - PADDLE_W - 0.02f, PADDLE_Y + PADDLE_H + 0.02f);
    glEnd();

    // Paddle Core
    glColor4f(1.0f, 0.5f, 0.2f, 1.0f); 
    glBegin(GL_POLYGON);
        glVertex2f(paddleX - PADDLE_W, PADDLE_Y - PADDLE_H);
        glVertex2f(paddleX + PADDLE_W, PADDLE_Y - PADDLE_H);
        glVertex2f(paddleX + PADDLE_W, PADDLE_Y + PADDLE_H);
        glVertex2f(paddleX - PADDLE_W, PADDLE_Y + PADDLE_H);
    glEnd();

    // Paddle Top Edge Highlight (gives a bit of 3D feel)
    glColor4f(1.0f, 0.8f, 0.5f, 1.0f);
    glBegin(GL_POLYGON);
        glVertex2f(paddleX - PADDLE_W, PADDLE_Y + PADDLE_H - 0.01f);
        glVertex2f(paddleX + PADDLE_W, PADDLE_Y + PADDLE_H - 0.01f);
        glVertex2f(paddleX + PADDLE_W, PADDLE_Y + PADDLE_H);
        glVertex2f(paddleX - PADDLE_W, PADDLE_Y + PADDLE_H);
    glEnd();
    
    glDisable(GL_BLEND);
}

void drawBackground()
{
    // Deep gradient background
    glBegin(GL_QUADS);
        // Top: Dark Blue/Purple
        glColor3f(0.05f, 0.05f, 0.15f);
        glVertex2f(-1.0f,  1.0f);
        glVertex2f( 1.0f,  1.0f);
        
        // Bottom: Pure Black
        glColor3f(0.0f, 0.0f, 0.0f);
        glVertex2f( 1.0f, -1.0f);
        glVertex2f(-1.0f, -1.0f);
    glEnd();
}

void drawText(float x, float y, const char* text, void* font)
{
    glRasterPos2f(x, y);
    for (int i = 0; text[i] != '\0'; ++i)
        glutBitmapCharacter(font, text[i]);
}

void drawHUD()
{
    char buf[64];
    sprintf(buf, "SCORE: %d", score);
    
    // Text Drop Shadow
    glColor3f(0.0f, 0.0f, 0.0f);
    drawText(-0.94f, 0.89f, buf, GLUT_BITMAP_HELVETICA_18);
    
    // Main Text
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(-0.95f, 0.90f, buf, GLUT_BITMAP_HELVETICA_18);
}

void drawGameOver()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.75f);
    glBegin(GL_POLYGON);
        glVertex2f(-1, -1); glVertex2f( 1, -1);
        glVertex2f( 1,  1); glVertex2f(-1,  1);
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(1.0f, 0.2f, 0.4f);
    drawText(-0.25f, 0.15f, "SYSTEM FAILURE", GLUT_BITMAP_TIMES_ROMAN_24);

    char buf[64];
    sprintf(buf, "FINAL SCORE: %d", score);
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText(-0.22f, 0.0f, buf, GLUT_BITMAP_HELVETICA_18);

    glColor3f(0.5f, 0.8f, 1.0f);
    drawText(-0.35f, -0.15f, "PRESS 'R' TO REBOOT  |  'ESC' TO ABORT", GLUT_BITMAP_HELVETICA_12);
}

void update(int value)
{
    if (!gameOver)
    {
        // Record trail position
        Vector2 pos; pos.x = ballX; pos.y = ballY;
        ballTrail.push_back(pos);
        if(ballTrail.size() > TRAIL_LENGTH) {
            ballTrail.erase(ballTrail.begin());
        }

        ballX += ballVelX;
        ballY += ballVelY;

        // Wall collisions
        if (ballX - BALL_RADIUS < -1.0f) {
            ballX = -1.0f + BALL_RADIUS;
            ballVelX = -ballVelX;
            // Blue sparks for walls
            spawnParticles(-1.0f, ballY, 15, 0.2f, 0.8f, 1.0f, 0.03f); 
        }
        else if (ballX + BALL_RADIUS > 1.0f) {
            ballX = 1.0f - BALL_RADIUS;
            ballVelX = -ballVelX;
            spawnParticles(1.0f, ballY, 15, 0.2f, 0.8f, 1.0f, 0.03f);
        }

        if (ballY + BALL_RADIUS > 1.0f) {
            ballY = 1.0f - BALL_RADIUS;
            ballVelY = -ballVelY;
            spawnParticles(ballX, 1.0f, 15, 0.2f, 0.8f, 1.0f, 0.03f);
        }

        // Paddle collision
        if (ballY - BALL_RADIUS < PADDLE_Y + PADDLE_H && ballY + BALL_RADIUS > PADDLE_Y - PADDLE_H)
        {
            if (ballX + BALL_RADIUS > paddleX - PADDLE_W && ballX - BALL_RADIUS < paddleX + PADDLE_W)
            {
                if (ballVelY < 0) 
                {
                    ballY = PADDLE_Y + PADDLE_H + BALL_RADIUS;
                    ballVelY = -ballVelY;
                    score++;
                    
                    float hitFactor = (ballX - paddleX) / PADDLE_W;
                    ballVelX = hitFactor * 0.025f;

                    ballVelY += 0.001f; 
                    if (ballVelY > MAX_SPEED) ballVelY = MAX_SPEED;

                    // Orange explosion on paddle hit!
                    spawnParticles(ballX, ballY - BALL_RADIUS, 30, 1.0f, 0.6f, 0.1f, 0.04f);
                }
            }
        }

        // Bottom of screen (Missed)
        if (ballY - BALL_RADIUS < -1.0f)
        {
            gameOver = true;
            // Big red explosion for Game Over
            spawnParticles(ballX, -1.0f, 60, 1.0f, 0.2f, 0.2f, 0.06f); 
        }
    }

    updateParticles();

    glutPostRedisplay();
    glutTimerFunc(TIMER_INTERVAL, update, 0);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    drawBackground();

    // Draw Grid Lines (Arena vibe)
    glColor4f(1.0f, 1.0f, 1.0f, 0.03f);
    glEnable(GL_BLEND);
    glBegin(GL_LINES);
    for(float i = -1.0f; i <= 1.0f; i += 0.2f) {
        glVertex2f(i, -1.0f); glVertex2f(i, 1.0f); // Vertical
        glVertex2f(-1.0f, i); glVertex2f(1.0f, i); // Horizontal
    }
    glEnd();
    glDisable(GL_BLEND);

    // Draw Borders (Neon Blue)
    glLineWidth(3.0f);
    glColor3f(0.1f, 0.5f, 1.0f);
    glBegin(GL_LINE_STRIP);
        glVertex2f(-0.99f, -1.0f);
        glVertex2f(-0.99f,  0.99f);
        glVertex2f( 0.99f,  0.99f);
        glVertex2f( 0.99f, -1.0f);
    glEnd();
    glLineWidth(1.0f);

    drawTrail();
    if (!gameOver) drawBall(); // Don't draw the ball if it died
    drawPaddle();
    drawParticles();
    drawHUD();

    if (gameOver) drawGameOver();

    glutSwapBuffers();
}

void keyboard(int key, int /*x*/, int /*y*/)
{
    if (gameOver) return;

    switch (key)
    {
        case GLUT_KEY_LEFT:
            paddleX -= PADDLE_SPEED;
            if (paddleX - PADDLE_W < -1.0f) paddleX = -1.0f + PADDLE_W;
            break;
        case GLUT_KEY_RIGHT:
            paddleX += PADDLE_SPEED;
            if (paddleX + PADDLE_W > 1.0f) paddleX = 1.0f - PADDLE_W;
            break;
    }
}

void normalKeys(unsigned char key, int /*x*/, int /*y*/)
{
    if (key == 27) exit(0); 
    if (key == 'r' || key == 'R') {
        if (gameOver) initGame();
    }
}

void reshape(int w, int h)
{
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char** argv)
{
    srand(static_cast<unsigned>(time(0)));
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutInitWindowPosition(100, 50);
    glutCreateWindow("Neon Bounce!");

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutSpecialFunc(keyboard);
    glutKeyboardFunc(normalKeys);
    glutTimerFunc(TIMER_INTERVAL, update, 0);

    initGame();
    glutMainLoop();
    return 0;
}
