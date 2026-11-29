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
    float openHeight = 0;
    float targetX = 0, targetY = 0, targetWidth = 0, targetHeight = 0;

    void setTarget(float centerX, float centerY, float w, float h);
    void snapToTarget();
    void advance(bool closing);
};

struct HeadPose
{
    float yawDegrees = 0;
    float pitchDegrees = 0;
};

class FaceAnimation
{
public:
    FaceShape leftEye, rightEye, mouth;
    Emotion emotion = NEUTRAL;
    bool blinking = false;
    HeadPose pose;

    void begin();
    void updateBehavior(unsigned long now);
    void advanceFrame();

private:
    unsigned long lastEmotionTime = 0, emotionInterval = 3200;
    unsigned long lastBlinkTime = 0, blinkInterval = 3000;
    unsigned long turnStarted = 0, turnInterval = 900;
    HeadPose turnFrom, turnTo;

    void setEmotion(Emotion next);
    void updateHeadPose(unsigned long now);
};
