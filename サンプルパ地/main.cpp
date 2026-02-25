#include "DxLib.h"
#include "Effect.h"
#include <vector>
#include <cmath>
#include <random>

#define WIN_MAX_X 1200
#define WIN_MAX_Y 800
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
    EffectManager effect; // 演出管理クラスのインスタンス
    int holdingBalls = 1000; // 初期出玉数
    int shotTimer = 0;

    // --- 釘の配置---

// 1. 天釘 (一番上のアーチ)
    for (int i = 0; i < 300; ++i) {
        float angle = PI + (PI * i / 300.0f); // 180度から360度まで
        float px = 300.0f + cos(angle) * 250.0f;
        float py = 300.0f + sin(angle) * 250.0f;
        pins2.push_back({ px, py, 3.0f });
    }

    // 2. 中央に行くための釘
    for (int i = 0; i < 15; ++i) {
        // iを0.0〜1.0の範囲に正規化（20個なら 19.0f で割ると正確です）
        float t = i / 49.0f;

        // px: 右方向に進む（100からスタートして右へ）
        float px = 200.0f - (t * t) * 200.0f;

        // py: 【修正ポイント】上方向に進む（マイナスにする）
        // 300.0f をスタート地点として、右に行くほど（tが増えるほど）上に上がります
        float py = 415.0f - i * 15.0f;

        pins.push_back({ px, py, 2.5f });
    }
    for (int i = 0; i < 15; ++i) {
        // iを0.0〜1.0の範囲に正規化（20個なら 19.0f で割ると正確です）
        float t = i / 29.0f;

        // px: 右方向に進む（100からスタートして右へ）
        float px = 125.0f + (t * t) * 200.0f;

        // py: 【修正ポイント】上方向に進む（マイナスにする）
        // 300.0f をスタート地点として、右に行くほど（tが増えるほど）上に上がります
        float py = 315.0f + i * 10.0f;

        pins.push_back({ px, py, 2.5f });
    }

    // 3. 袴 (はかま：中央下の逆三角形)
    float hakama_x[2] = { 175.0f, 425.0f }; // 左右2か所
    for (int k = 0; k < 2; ++k) {
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j <= i; ++j) {
                float px = hakama_x[k] + j * 40.0f - i * 20.0f;
                float py = 675.0f + i * 20.0f;
                pins.push_back({ px, py, 2.5f });
            }
        }
    }

    //4 中央に向けての斜めジグザグ釘
    for (int i = 0; i < 10; ++i) { // 縦の厚み（6段）
        for (int j = 0; j < 8; ++j) { // 横の広がり（12列に拡大）

            // 進捗率（列数に合わせて分母を調整）
            float t = j / 14.0f;

            // 1. ベースとなるワイドな曲線
            // 100.0fからスタートして、横に大きく300pxほど広げる
            float baseX = 150.0f + j * 40.0f;

            // 2. 右下下がりの曲線（y座標）
            // 幅を出すために落差を120.0fに広げ、i（段数）による縦の間隔も加算
            float baseY = 450.0f + (t * t) * 200.0f + (i * 20.0f);

            // 3. ジグザグ（千鳥配置）
            // 偶数行と奇数行で15px（釘の間隔の半分程度）ずらす
            float zigzagOffset = (i % 2 == 0) ? 0.0f : 20.0f;

            float px = baseX + zigzagOffset;
            float py = baseY;

            pins.push_back({ px, py, 2.5f });
        }
    }


    // --- 当たり穴の配置 ---
    pockets.push_back({ 300, 750, 22.5f }); // 中央の当たり

    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0) {
        ClearDrawScreen();

        //画面真ん中を線で分割
        DrawBox(598, 0, 602, 800, GetColor(0, 0, 0), TRUE);

        // 1. 玉の打ち出し (左クリックで左打ち)
        // 条件に「holdingBalls > 0」を追加
        if ((GetMouseInput() & MOUSE_INPUT_LEFT) != 0 && shotTimer <= 0 && holdingBalls > 0) {
            float r = (float)rand() / RAND_MAX + 3.0f;
            float vx = ((float)rand() / RAND_MAX) * 2.5f;

            // 玉を生成
            Ball b = { 20, 650, r, -30.0f + vx, true };
            balls.push_back(b);

            holdingBalls--; // 出玉を1つ減らす
            shotTimer = 40; // 少し連射速度を上げても良いかもしれません
        }
        // 右打ち (同様に条件追加)
        else if ((GetMouseInput() & MOUSE_INPUT_RIGHT) != 0 && shotTimer <= 0 && holdingBalls > 0) {
            Ball b = { 20, 650, 4.0f , -50.0f, true };
            balls.push_back(b);

            holdingBalls--; // 出玉を1つ減らす
            shotTimer = 40;
        }

        // デバッグ用
        else if ((GetMouseInput() & MOUSE_INPUT_MIDDLE) != 0 && shotTimer <= 0 && holdingBalls > 0) {
            Ball b = { 300, 600, 4.0f , 0.0f, true };
            balls.push_back(b);

            holdingBalls--; // 出玉を1つ減らす
            shotTimer = 1;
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

                // --- 保留穴判定 --- (Main.cpp 内のループ)
                for (const auto& pocket : pockets) {
                    float dx = b.x - pocket.x;
                    float dy = b.y - pocket.y;
                    if (sqrt(dx * dx + dy * dy) < pocket.radius) {
                        holdingBalls += 5; // 入賞で5発払い出し
                        b.active = false;

                        // ★演出クラスに「保留追加」を通知する
                        effect.OnPocketIn();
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

        // --- 3. 更新と描画 ---
        effect.Update(holdingBalls); // 演出状態の更新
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

        // UIの表示
        unsigned int UI_Color = GetColor(0, 0, 0);

        if (holdingBalls <= 0) {
            DrawString(200, 400, "GAME OVER - 玉切れです", GetColor(255, 0, 0));
        }

        DrawString(20, 40, "マウス左:左打ち\nマウス右:右打ち", UI_Color);

        effect.Draw(); // 演出（UI）の描画

        ScreenFlip();
    }

    DxLib_End();
    return 0;
}