#include "raylib.h"
#include <vector>

// ------------------- STRUCTS -------------------
struct Bullet {
    Vector2 pos;
    float speed;
    float radius;
    bool active;
    int dir; // +1 = up, -1 = down
    Color color;
};

struct Ship {
    Rectangle rect;
    float speed;
    bool alive;
    float fireCooldown;
    float fireTimer;
    std::vector<Bullet> bullets;
};

// ------------------- BULLET HELPERS -------------------
static void FireBullet(Ship& s, int dir, float speed, float radius, Color color) {
    if (s.fireTimer > 0.0f) return;
    Bullet b{};
    if (dir > 0) {
        b.pos = { s.rect.x + s.rect.width * 0.5f, s.rect.y };
    }
    else {
        b.pos = { s.rect.x + s.rect.width * 0.5f, s.rect.y + s.rect.height };
    }
    b.speed = speed;
    b.radius = radius;
    b.active = true;
    b.dir = dir;
    b.color = color;
    s.bullets.push_back(b);
    s.fireTimer = s.fireCooldown;
}

static void UpdateBullets(std::vector<Bullet>& bullets, float dt, int screenH) {
    for (auto& b : bullets) {
        if (!b.active) continue;
        b.pos.y -= b.speed * b.dir * dt;
        if (b.pos.y < -20 || b.pos.y > screenH + 20) b.active = false;
    }
}

static void DrawBullets(const std::vector<Bullet>& bullets) {
    for (const auto& b : bullets) {
        if (!b.active) continue;
        DrawCircleV(b.pos, b.radius * 2.0f, Fade(b.color, 0.3f));
        DrawCircleV(b.pos, b.radius, b.color);
    }
}

// ------------------- MAIN -------------------
int main() {
    const int screenW = 740;
    const int screenH = 700;
    InitWindow(screenW, screenH, "Space Shooter - SYED SAIF ALI");

    SetTargetFPS(60);

    // Player
    Ship player{};
    player.rect = { screenW / 2.0f - 30, screenH - 80.0f, 60.0f, 40.0f };
    player.speed = 360.0f;
    player.alive = true;
    player.fireCooldown = 0.22f;
    player.fireTimer = 0.0f;

    int lives = 3;
    int score = 0;
    bool gameOver = false;
    int level = 1;

    // Enemies setup
    const int rows = 5;
    const int cols = 10;
    const float enemyW = 40;
    const float enemyH = 40;
    const float gapX = 20;
    const float gapY = 20;
    const float startX = 80;
    const float startY = 100;

    std::vector<Ship> enemies;
    auto ResetEnemies = [&](int lvl) {
        enemies.clear();
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                Ship e{};
                e.rect = { startX + c * (enemyW + gapX), startY + r * (enemyH + gapY), enemyW, enemyH };
                e.speed = 80.0f;
                e.alive = true;
                e.fireCooldown = 1.0f;
                e.fireTimer = GetRandomValue(0, 100) / 100.0f;
                enemies.push_back(e);
            }
        }
        };
    ResetEnemies(level);

    int enemyDir = 1;
    float enemyStepDown = 10.0f;    // smoother descent
    float globalEnemySpeed = 60.0f; // base horizontal speed

    float enemyFireInterval = 0.8f;
    float enemyFireTimer = 1.0f;

    // Starfield
    const int starCount = 150;
    std::vector<Vector2> stars(starCount);
    for (int i = 0; i < starCount; i++) {
        stars[i] = { (float)GetRandomValue(0, screenW), (float)GetRandomValue(0, screenH) };
    }

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        if (!gameOver) {
            if (player.fireTimer > 0.0f) player.fireTimer -= dt;
            enemyFireTimer -= dt;

            // Player movement
            if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
                player.rect.x -= player.speed * dt;
            }
            if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
                player.rect.x += player.speed * dt;
            }
            if (player.rect.x < 10) player.rect.x = 10;
            if (player.rect.x + player.rect.width > screenW - 10) player.rect.x = screenW - 10 - player.rect.width;

            if (IsKeyDown(KEY_SPACE)) {
                FireBullet(player, +1, 900.0f, 5.0f, YELLOW);
            }

            UpdateBullets(player.bullets, dt, screenH);

            // Enemy movement
            bool hitEdge = false;
            for (auto& e : enemies) {
                if (!e.alive) continue;
                e.rect.x += globalEnemySpeed * enemyDir * dt;
                if (e.rect.x < 10 || e.rect.x + e.rect.width > screenW - 10) {
                    hitEdge = true;
                }
            }
            if (hitEdge) {
                enemyDir *= -1;
                for (auto& e : enemies) {
                    if (!e.alive) continue;
                    e.rect.y += enemyStepDown;
                    if (e.rect.y + e.rect.height >= player.rect.y) {
                        gameOver = true;
                    }
                }
            }

            // Enemy shooting
            if (enemyFireTimer <= 0.0f) {
                std::vector<int> aliveIdx;
                for (int i = 0; i < (int)enemies.size(); ++i) {
                    if (enemies[i].alive) aliveIdx.push_back(i);
                }
                if (!aliveIdx.empty()) {
                    int idx = aliveIdx[GetRandomValue(0, (int)aliveIdx.size() - 1)];
                    Ship& shooter = enemies[idx];
                    if (shooter.fireTimer <= 0.0f) {
                        FireBullet(shooter, -1, 500.0f, 5.0f, RED);
                    }
                }
                enemyFireTimer = enemyFireInterval;
            }

            for (auto& e : enemies) {
                if (e.fireTimer > 0.0f) e.fireTimer -= dt;
                UpdateBullets(e.bullets, dt, screenH);
            }

            // Player bullets hit enemies
            for (auto& b : player.bullets) {
                if (!b.active) continue;
                for (auto& e : enemies) {
                    if (!e.alive) continue;
                    if (CheckCollisionCircleRec(b.pos, b.radius, e.rect)) {
                        b.active = false;
                        e.alive = false;
                        score += 10;
                        break;
                    }
                }
            }

            // Enemy bullets hit player
            for (auto& e : enemies) {
                for (auto& b : e.bullets) {
                    if (!b.active) continue;
                    if (CheckCollisionCircleRec(b.pos, b.radius, player.rect)) {
                        b.active = false;
                        lives -= 1;
                        if (lives <= 0) {
                            gameOver = true;
                        }
                    }
                }
            }

            // Check wave cleared
            bool anyAlive = false;
            int aliveCount = 0;
            for (auto& e : enemies) {
                if (e.alive) { anyAlive = true; aliveCount++; }
            }
            if (!anyAlive) {
                // Next level
                level++;
                ResetEnemies(level);
                enemyDir = 1;
                globalEnemySpeed = 60.0f + (level * 10); // faster each wave
                enemyFireInterval = std::max(0.4f, 0.8f - level * 0.05f);
            }
            else {
                // Speed scales with fewer enemies
                globalEnemySpeed = 40.0f + (enemies.size() - aliveCount) * 2.0f;
            }
        }
        else {
            if (IsKeyPressed(KEY_R)) {
                player.rect = { screenW / 2.0f - 30, screenH - 80.0f, 60.0f, 40.0f };
                player.bullets.clear();
                player.alive = true;
                player.fireTimer = 0.0f;
                lives = 3;
                score = 0;
                level = 1;
                gameOver = false;

                ResetEnemies(level);
                enemyDir = 1;
                globalEnemySpeed = 60.0f;
                enemyFireInterval = 0.8f;
                enemyFireTimer = 1.0f;
            }
        }

        // ---------------- DRAW ----------------
        BeginDrawing();
        ClearBackground(BLACK);

        // Starfield
        for (int i = 0; i < starCount; i++) {
            DrawPixelV(stars[i], Fade(WHITE, 0.8f));
            stars[i].y += 100 * dt;
            if (stars[i].y > screenH) {
                stars[i].y = 0;
                stars[i].x = (float)GetRandomValue(0, screenW);
            }
        }

        DrawText(TextFormat("SCORE: %d", score), 18, 18, 28, GOLD);
        DrawText(TextFormat("LIVES: %d", lives), 18, 52, 24, LIGHTGRAY);
        DrawText(TextFormat("LEVEL: %d", level), 18, 80, 24, GREEN);

        // Player
        Vector2 p1 = { player.rect.x + player.rect.width / 2, player.rect.y };
        Vector2 p2 = { player.rect.x, player.rect.y + player.rect.height };
        Vector2 p3 = { player.rect.x + player.rect.width, player.rect.y + player.rect.height };
        DrawTriangle(p1, p2, p3, SKYBLUE);
        DrawTriangle(p1, p2, p3, Fade(SKYBLUE, 0.3f));

        DrawBullets(player.bullets);

        // Enemies
        for (const auto& e : enemies) {
            if (e.alive) {
                float cx = e.rect.x + e.rect.width / 2;
                float cy = e.rect.y + e.rect.height / 2;
                float r = e.rect.width / 2;
                DrawCircle(cx, cy, r + 6, Fade(RED, 0.3f));
                DrawCircle(cx, cy, r, RED);
            }
            DrawBullets(e.bullets);
        }

        if (gameOver) {
            const char* msg = "GAME OVER - PRESS R TO RESTART";
            int tw = MeasureText(msg, 28);
            DrawText(msg, screenW / 2 - tw / 2, screenH / 2 - 14, 28, RAYWHITE);
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
