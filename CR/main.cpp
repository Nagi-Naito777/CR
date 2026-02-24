#include "DxLib.h"
#include <iostream>
#include <vector>
#include <cmath>

#define WIN_MAX_X 600		//ウィンドウの横方向サイズ
#define WIN_MAX_Y 700		//ウィンドウの縦方向サイズ
#define WIN_POS_X 0			//ウィンドウの横方向の原点座標
#define WIN_POS_Y 0			//ウィンドウの縦方向の原点座標

#define BALL_SHOT_TIME 15   //玉発射の時間間隔マクロ

// パラメータ
#define PI 3.1415926535                 // 円周率
#define handleStrength 0.8              // 80%の強さ
#define maxSpeed 10.0                   // 最大速度
#define launchAngle 70.0 * PI / 180.0   // 打ち上げ角度（ラジアン）

// 初速の計算
double v0 = handleStrength * maxSpeed;
double vx = v0 * cos(launchAngle);
double vy = v0 * sin(launchAngle);

struct Ball {
    double x, y;
    double vx, vy;
    double radius = 5.5; // 半径
    bool active;
};

void simulatePachinko() {
    Ball ball;
    // 初期条件: 右上方向へ射出
    ball.vx = 5.0;
    ball.vy = 10.0;

    double dt = 0.1; // 時間刻み
    double gravity = -0.5; // 簡易重力

    for (int i = 0; i < 20; ++i) {
        // 運動方程式
        ball.vy += gravity * dt;
        ball.x += ball.vx * dt;
        ball.y += ball.vy * dt;

        // 地面衝突判定 (y=0)
        if (ball.y < 0) {
            ball.y = 0;
            ball.vy = -ball.vy * 0.5; // 跳ね返り係数0.5
        }

        std::cout << "Time " << i << ": Pos(" << ball.x << ", " << ball.y
            << ") Vel(" << ball.vx << ", " << ball.vy << ")" << std::endl;
    }
}

// 絵柄の種類（例）
enum Symbol { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE };

// リール配列（本来は21コマ程度）
int reelLayout[3][9] = {
    { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE }, // 左
    { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE }, // 中
    { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE }  // 右
};

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    ChangeWindowMode(TRUE);

    //Window Init (Windowの初期化)
    SetWindowInitPosition(WIN_POS_X, WIN_POS_Y);	//背景ポジション
    SetWindowText("まぜそばファンタスティック");			//背景タイトル
    SetGraphMode(WIN_MAX_X, WIN_MAX_Y, 32);			//背景サイズ
    SetBackgroundColor(255, 255, 255);				//背景色
    SetDrawScreen(DX_SCREEN_BACK);					//背景を表示
    DxLib_Init();

    std::vector<Ball> balls;

    while (ProcessMessage() == 0 && CheckHitKey(KEY_INPUT_ESCAPE) == 0) {
        // 玉打ち出し
        if (CheckHitKey(KEY_INPUT_SPACE)) {
            Ball b = { 320, 50, (float)(rand() % 5 - 2), 5.0f, true };
            balls.push_back(b);
        }

        // 玉の更新
        for (auto& b : balls) {
            if (!b.active) continue;
            b.x += b.vx;
            b.y += b.vy;
            b.vy += 0.2f; // 重力
            if (b.y > 480) b.active = false; // 画面下で消える
        }

        // 描画
        ClearDrawScreen();
        for (auto& b : balls) {
            if (b.active) DrawCircle((int)b.x, (int)b.y, 5, GetColor(255, 0, 0), TRUE);
        }
        ScreenFlip();
    }

    DxLib_End();
    return 0;
}
