#pragma once

// Порядок эмоций совпадает с порядком кадров в массиве рисунков
enum Emotion
{
    NEUTRAL,
    HAPPY,
    SAD,
    SURPRISED,
    SLEEPY,
    ANGRY,
    EMOTION_COUNT
};

struct FaceShape
{
    float x = 0, y = 0, width = 0, height = 0;
    float targetX = 0, targetY = 0, targetWidth = 0, targetHeight = 0;
    float offsetX = 0, offsetY = 0;

    void setTarget(float centerX, float centerY, float w, float h);
    void snapToTarget();
    void advance(bool closing);
};

class FaceAnimation
{
public:
    FaceShape leftEye, rightEye, mouth;
    Emotion emotion = NEUTRAL;
    bool blinking = false;

    void begin();
    void updateBehavior(unsigned long now);
    void advanceFrame();

private:
    unsigned long lastActionTime = 0, actionInterval = 2000;
    unsigned long lastBlinkTime = 0, blinkInterval = 3000;

    void setEmotion(Emotion next);
    void shiftGaze();
};
