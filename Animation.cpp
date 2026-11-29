#include "Animation.hpp"
#include <Arduino.h>

void FaceShape::setTarget(float centerX, float centerY, float w, float h)
{
    targetX = centerX;
    targetY = centerY;
    targetWidth = w;
    targetHeight = h;
}

void FaceShape::snapToTarget()
{
    x = targetX;
    y = targetY;
    width = targetWidth;
    height = targetHeight;
    openHeight = targetHeight;
}

void FaceShape::advance(bool closing)
{
    // За кадр проходим четверть оставшегося пути к цели
    constexpr float easing = 0.25f;
    const float nextHeight = closing ? 2 : targetHeight;
    x += (targetX - x) * easing;
    y += (targetY - y) * easing;
    width += (targetWidth - width) * easing;
    height += (nextHeight - height) * easing;
    openHeight += (targetHeight - openHeight) * easing;
}

void FaceAnimation::begin()
{
    turnStarted = lastEmotionTime = lastBlinkTime = millis();
    setEmotion(NEUTRAL);
    leftEye.snapToTarget();
    rightEye.snapToTarget();
    mouth.snapToTarget();
}

void FaceAnimation::setEmotion(Emotion next)
{
    // Для каждой детали задаём центр, ширину и высоту в пикселях
    emotion = next;
    switch (next)
    {
    case NEUTRAL:
        leftEye.setTarget(40, 26, 24, 40);
        rightEye.setTarget(88, 26, 24, 40);
        mouth.setTarget(64, 55, 16, 4);
        break;
    case HAPPY:
        leftEye.setTarget(40, 20, 28, 20);
        rightEye.setTarget(88, 20, 28, 20);
        mouth.setTarget(64, 55, 30, 9);
        break;
    case SAD:
        leftEye.setTarget(44, 34, 20, 24);
        rightEye.setTarget(84, 34, 20, 24);
        mouth.setTarget(64, 56, 12, 4);
        break;
    case SURPRISED:
        leftEye.setTarget(40, 20, 20, 44);
        rightEye.setTarget(88, 20, 20, 44);
        mouth.setTarget(64, 56, 10, 11);
        break;
    case SLEEPY:
        leftEye.setTarget(40, 38, 24, 8);
        rightEye.setTarget(88, 38, 24, 8);
        mouth.setTarget(64, 56, 8, 3);
        break;
    case ANGRY:
        leftEye.setTarget(48, 30, 22, 22);
        rightEye.setTarget(80, 30, 22, 22);
        mouth.setTarget(64, 55, 22, 3);
        break;
    case EMOTION_COUNT:
        break;
    }
}

static float smoothStep(float progress)
{
    return progress * progress * (3.0f - 2.0f * progress);
}

void FaceAnimation::updateHeadPose(unsigned long now)
{
    unsigned long age = now - turnStarted;
    if (age >= turnInterval)
    {
        turnFrom = pose;
        if (turnTo.yawDegrees != 0 && random(3) == 0)
            turnTo = {};
        else
        {
            turnTo.yawDegrees = random(8, 19) * (random(2) ? 1 : -1);
            turnTo.pitchDegrees = random(-5, 6);
        }
        turnStarted = now;
        turnInterval = random(1800, 3500);
        age = 0;
    }

    // На большой поворот отводим больше времени, чтобы взгляд не перескакивал.
    const float yawChange = turnTo.yawDegrees - turnFrom.yawDegrees;
    const float pitchChange = turnTo.pitchDegrees - turnFrom.pitchDegrees;
    const float angle = fmaxf(fabsf(yawChange), fabsf(pitchChange));
    const float durationMs = 240.0f + 10.0f * angle;
    if (age >= durationMs)
    {
        pose = turnTo;
        return;
    }
    const float progress = smoothStep(age / durationMs);
    pose.yawDegrees = turnFrom.yawDegrees + yawChange * progress;
    pose.pitchDegrees = turnFrom.pitchDegrees + pitchChange * progress;
}

void FaceAnimation::updateBehavior(unsigned long now)
{
    updateHeadPose(now);
    if (!blinking && now - lastBlinkTime > blinkInterval)
    {
        blinking = true;
        lastBlinkTime = now;
        blinkInterval = random(2000, 6000);
    }
    else if (blinking && now - lastBlinkTime > 150)
    {
        blinking = false;
        lastBlinkTime = now;
    }

    if (now - lastEmotionTime > emotionInterval)
    {
        lastEmotionTime = now;
        emotionInterval = random(2500, 5500);
        setEmotion(static_cast<Emotion>(random(0, EMOTION_COUNT)));
    }
}

void FaceAnimation::advanceFrame()
{
    leftEye.advance(blinking);
    rightEye.advance(blinking);
    mouth.advance(false);
}
