#pragma once
#include "DxLib.h"
#include <random>

// リールの絵柄の種類
enum Symbol { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE };

#ifndef HORYU_MAX
#define HORYU_MAX 8
#define HORYU_CELL 50
#endif

static int reelLayout[3][9] = {
    { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE },
    { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE },
    { ONE, TWO, THREE, FOUR, FIVE, SIX, SEVEN, EIGHT, NINE }
};

class EffectManager {
private:
    std::mt19937 gen;
    int reelResults[3] = { 1, 1, 1 };

    bool isSpinning = false;
    int spinTimer = 0;

    // ★追加：結果表示待ちのフラグとタイマー
    bool isResultWaiting = false;
    int resultWaitTimer = 0;

    int jackpotTimer = 0;
    bool isPlayingJackpot = false;
    int displayScore = 0;
    int horyuCount = 0;

public:
    EffectManager() : gen(std::random_device{}()) {}

    void OnPocketIn() {
        if (horyuCount < HORYU_MAX) horyuCount++;
    }

    void StartJackpot() {
        isPlayingJackpot = true;
        jackpotTimer = 60 * 3;
    }

    void Update(int currentScore) {
        displayScore = currentScore;

        // 1. 保留消化ロジック（回転中・結果表示中・JP中でない時に開始）
        if (!isSpinning && !isResultWaiting && !isPlayingJackpot && horyuCount > 0) {
            horyuCount--;
            isSpinning = true;
            spinTimer = 90;
        }

        // 2. ジャックポット演出の更新
        if (isPlayingJackpot) {
            jackpotTimer--;
            if (jackpotTimer <= 0) isPlayingJackpot = false;
        }

        // 3. スロット回転処理
        if (isSpinning) {
            spinTimer--;
            std::uniform_int_distribution<> dist(0, 8);
            for (int i = 0; i < 3; ++i) {
                reelResults[i] = reelLayout[i][dist(gen)] + 1;
            }

            if (spinTimer <= 0) {
                isSpinning = false;
                // ★回転終了後、すぐに判定せず「待ち」に入る
                isResultWaiting = true;
                resultWaitTimer = 60; // 1秒間 (60fps)
            }
        }

        // 4. ★追加：結果表示待ち処理
        if (isResultWaiting) {
            resultWaitTimer--;
            if (resultWaitTimer <= 0) {
                isResultWaiting = false; // 1秒経ったので解除

                // ここで初めて「当たり判定」を行う
                if (reelResults[0] == reelResults[1] && reelResults[1] == reelResults[2]) {
                    StartJackpot();
                }
            }
        }
    }

    void Draw() {
        // 出玉数表示
        DrawFormatString(620, 20, GetColor(0, 0, 0), "持玉: %d", displayScore);

        // 保留の描画
        DrawString(620, 60, "保留:", GetColor(0, 0, 0));
        for (int i = 0; i < horyuCount; i++) {
            DrawCircle(670 + i * 25, 70, 8, GetColor(255, 0, 0), TRUE);
        }

        // スロット表示
        int offsetX = 750;
        for (int i = 0; i < 3; i++) {
            DrawBox(offsetX + i * 80, 200, offsetX + 70 + i * 80, 270, GetColor(200, 200, 200), TRUE);
            DrawFormatString(offsetX + 25 + i * 80, 225, GetColor(0, 0, 0), "%d", reelResults[i]);
        }

        // 状態表示（デバッグ用：必要なければ消してOK）
        if (isResultWaiting) {
            DrawString(offsetX, 170, "STOP!", GetColor(0, 128, 0));
        }

        if (isPlayingJackpot) {
            if ((jackpotTimer / 10) % 2 == 0) {
                DrawString(800, 400, "★ JACKPOT ★", GetColor(255, 0, 0));
                DrawCircle(900, 450, 100 + (jackpotTimer % 10), GetColor(255, 255, 0), FALSE);
            }
        }
    }
};