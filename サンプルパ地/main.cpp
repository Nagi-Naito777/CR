#include "DxLib.h"
#include <vector>
#include <cmath>
#include <random>

#define WIN_MAX_X 600
#define WIN_MAX_Y 700
#define BALL_RADIUS 5.5
#define GRAVITY 1.0f
#define BOUNCE 0.5f       // 跳ね返り係数

#define PI 3.1415926535                 // 円周率

// 玉の構造体
struct Ball {
    float x, y;
    float vx, vy;
    bool active;
};

// 釘の構造体
struct Pin {
    float x, y;
    float radius;
};

// 釘の構造体
struct Pin2 {
    float x, y;
    float radius;
};

// 当たり穴の構造体
struct Pocket {
    float x, y;
    float radius;
};

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    ChangeWindowMode(TRUE);
    SetWindowInitPosition(0, 0);
    SetWindowText("まぜそばファンタスティック");
    SetGraphMode(WIN_MAX_X, WIN_MAX_Y, 32);
    SetBackgroundColor(255, 255, 255);				//背景色
    if (DxLib_Init() == -1) return -1;
    SetDrawScreen(DX_SCREEN_BACK);

    // 準備（関数の外や初期化時に一度だけ行う）
    std::random_device rd;
    std::mt19937 gen(rd()); // 高性能な乱数生成器

    std::vector<Ball> balls;
    std::vector<Pin> pins;
    std::vector<Pin2> pins2;
    std::vector<Pocket> pockets;
    int score = 0;
    int shotTimer = 0;

    // --- 釘の配置 (パチンコらしいレイアウト) ---

// 1. 天釘 (一番上のアーチ)
    for (int i = 0; i < 300; ++i) {
        float angle = PI + (PI * i / 300.0f); // 180度から360度まで
        float px = 300.0f + cos(angle) * 250.0f;
        float py = 300.0f + sin(angle) * 250.0f;
        pins2.push_back({ px, py, 3.0f });
    }

    // 2. 山釘 (中央へ向かう斜めのライン)
    for (int i = 0; i < 20; ++i) {
        // 左側
        pins2.push_back({ 100.0f + i * 5.0f, 325.0f + i * 2.5f, 3.0f });
    }

    // 3. 袴 (はかま：中央下の逆三角形)
    float hakama_x[2] = { 150.0f, 450.0f }; // 左右2か所
    for (int k = 0; k < 2; ++k) {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j <= i; ++j) {
                float px = hakama_x[k] + j * 50.0f - i * 25.0f;
                float py = 550.0f + i * 25.0f;
                pins.push_back({ px, py, 5.0f });
            }
        }
    }

    // 4. バラ釘 (中央のランダムな障害物)
    for (int i = 0; i < 6; ++i) {
        for (int j = 0; j < 7; ++j) {
            float px = 140.0f + j * 50.0f + (i % 2 * 25.0f);
            float py = 375.0f + i * 27.5f;
            pins.push_back({ px, py, 2.5f });
        }
    }

    // --- 当たり穴の配置 ---
    pockets.push_back({ 300, 600, 20.0f }); // 中央の当たり

    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0) {
        ClearDrawScreen();

        // 1. 玉の打ち出し (左クリックで左打ち)
        if ((GetMouseInput() & MOUSE_INPUT_LEFT) != 0 && shotTimer <= 0) {
            // 左下の発射台から打ち出し
            float r = (float)rand() / RAND_MAX + 3.0f;
            float vx = ((float)rand() / RAND_MAX) * 2.5f;
            Ball b = { 20, 650, r, -30.0f + vx, true };
            balls.push_back(b);
            shotTimer = 40; // 発射間隔
        }
        //右打ちの時は威力4.0f、-50.0f
        else if ((GetMouseInput() & MOUSE_INPUT_RIGHT) != 0 && shotTimer <= 0) {
            // 左下の発射台から打ち出し
            Ball b = { 20, 650, 4.0f , -50.0f, true };
            balls.push_back(b);
            shotTimer = 40; // 発射間隔
        }
        if (shotTimer > 0) shotTimer--;

        // 2. 更新処理 (物理演算の精度を上げるため3回に分けて計算)
        int subSteps = 3;
        for (int s = 0; s < subSteps; ++s) {
            for (auto& b : balls) {
                if (!b.active) continue;

                // 1/subSteps 分の移動と重力
                b.vy += GRAVITY / (float)subSteps;
                b.x += b.vx / (float)subSteps;
                b.y += b.vy / (float)subSteps;

                // --- 釘(pins)との衝突判定 ---
                for (const auto& pin : pins) {
                    float dx = b.x - pin.x;
                    float dy = b.y - pin.y;
                    float distSq = dx * dx + dy * dy;
                    float minDist = BALL_RADIUS + pin.radius;

                    if (distSq < minDist * minDist) {
                        float dist = sqrt(distSq);
                        float nx = dx / dist;
                        float ny = dy / dist;
                        float dot = b.vx * nx + b.vy * ny;

                        if (dot < 0) { // 釘に向かっている時のみ反射
                            b.vx = (b.vx - 2 * dot * nx) * BOUNCE;
                            b.vy = (b.vy - 2 * dot * ny) * BOUNCE;
                        }
                        b.x = pin.x + nx * minDist;
                        b.y = pin.y + ny * minDist;
                    }
                }

                // --- 天釘(pins2)との衝突判定 ---
                for (const auto& p2 : pins2) {
                    float dx = b.x - p2.x;
                    float dy = b.y - p2.y;
                    float distSq = dx * dx + dy * dy;
                    float minDist = BALL_RADIUS + p2.radius;

                    if (distSq < minDist * minDist) {
                        float dist = sqrt(distSq);
                        float nx = dx / dist;
                        float ny = dy / dist;
                        float dot = b.vx * nx + b.vy * ny;

                        if (dot < 0) { // 反射処理を追加
                            b.vx = (b.vx - 2 * dot * nx);
                            b.vy = (b.vy - 2 * dot * ny);
                        }
                        b.x = p2.x + nx * minDist;
                        b.y = p2.y + ny * minDist;
                    }
                }

                // --- 当たり穴判定 ---
                for (const auto& pocket : pockets) {
                    float dx = b.x - pocket.x;
                    float dy = b.y - pocket.y;
                    if (sqrt(dx * dx + dy * dy) < pocket.radius) {
                        score += 10;
                        b.active = false;
                        break; // 穴に入ったらこの玉のサブステップは終了
                    }
                }

                // --- 玉同士の衝突判定 ---
                for (size_t i = 0; i < balls.size(); ++i) {
                    if (!balls[i].active) continue;
                    for (size_t j = i + 1; j < balls.size(); ++j) { // 重複判定を避けるため i+1 から
                        if (!balls[j].active) continue;

                        float dx = balls[j].x - balls[i].x;
                        float dy = balls[j].y - balls[i].y;
                        float distSq = dx * dx + dy * dy;
                        float minDist = BALL_RADIUS * 2.0f; // 両方の半径の合計

                        if (distSq < minDist * minDist) {
                            float dist = sqrt(distSq);
                            if (dist == 0) continue; // 座標が完全に重なった場合の回避

                            float nx = dx / dist; // 法線
                            float ny = dy / dist;

                            // 1. 重なりを解消（押し出し）
                            float overlap = minDist - dist;
                            balls[i].x -= nx * overlap * 0.5f;
                            balls[i].y -= ny * overlap * 0.5f;
                            balls[j].x += nx * overlap * 0.5f;
                            balls[j].y += ny * overlap * 0.5f;

                            // 2. 衝突応答（相対速度の反射）
                            float rvx = balls[j].vx - balls[i].vx;
                            float rvy = balls[j].vy - balls[i].vy;
                            float dot = rvx * nx + rvy * ny;

                            if (dot < 0) { // 玉同士が近づいている場合のみ
                                float f = -(1.0f + BOUNCE) * dot * 0.5f;
                                balls[i].vx -= f * nx;
                                balls[i].vy -= f * ny;
                                balls[j].vx += f * nx;
                                balls[j].vy += f * ny;
                            }
                        }
                    }
                }

                // --- 壁判定 ---
                if (b.x < 0) { b.x = 0; b.vx *= -0.8f; }
                if (b.x > WIN_MAX_X) { b.x = WIN_MAX_X; b.vx *= -0.8f; }
                if (b.y > WIN_MAX_Y) b.active = false;
            }
        }

        // 3. 描画処理
        // 釘
        for (const auto& pin : pins) {
            DrawCircle((int)pin.x, (int)pin.y, (int)pin.radius, GetColor(175, 175, 0), TRUE);
        }
        //天釘(アーチ)
        for (const auto& pin2 : pins2) {
            DrawCircle((int)pin2.x, (int)pin2.y, (int)pin2.radius, GetColor(0, 0, 0), TRUE);
        }
        // 当たり穴
        for (const auto& pocket : pockets) {
            DrawCircle((int)pocket.x, (int)pocket.y, (int)pocket.radius, GetColor(255, 215, 0), FALSE);
            DrawString((int)pocket.x - 20, (int)pocket.y - 8, "CHANCE", GetColor(255, 0, 0));
        }
        // 玉
        for (const auto& b : balls) {
            if (b.active) DrawCircle((int)b.x, (int)b.y, (int)BALL_RADIUS, GetColor(150, 150, 150), TRUE);
        }

        DrawFormatString(20, 20, GetColor(0, 0, 0), "SCORE: %d", score);
        DrawString(20, 40, _T("SPACE: Shoot Ball"), GetColor(0, 0, 0));

        ScreenFlip();
    }

    DxLib_End();
    return 0;
}