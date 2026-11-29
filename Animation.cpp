#include "Animation.hpp"
#include <Arduino.h>

void FaceShape::setTarget(float centerX, float centerY, float w, float h)
{
    targetX = centerX;
    targetY = centerY;
    targetWidth = w;
    targetHeight = h;
    offsetX = offsetY = 0;
}

void FaceShape::snapToTarget()
{
    x = targetX + offsetX;
    y = targetY + offsetY;
    width = targetWidth;
    height = targetHeight;
}

void FaceShape::advance(bool closing)
{
    // За кадр проходим четверть оставшегося пути к цели
    constexpr float easing = 0.25f;
    const float nextHeight = closing ? 2 : targetHeight;
    x += (targetX + offsetX - x) * easing;
    y += (targetY + offsetY - y) * easing;
    width += (targetWidth - width) * easing;
    height += (nextHeight - height) * easing;
}

void FaceAnimation::begin()
{
    lastActionTime = lastBlinkTime = millis();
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

void FaceAnimation::shiftGaze()
{
    const float dx = random(-12, 13);
    const float dy = random(-8, 9);
    leftEye.offsetX = rightEye.offsetX = dx;
    leftEye.offsetY = rightEye.offsetY = dy;
    mouth.offsetX = dx * 0.5f;
}

void FaceAnimation::updateBehavior(unsigned long now)
{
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

    if (now - lastActionTime > actionInterval)
    {
        lastActionTime = now;
        actionInterval = random(1500, 4000);
        if (random(100) < 40)
        {
            shiftGaze();
        }
        else
        {
            setEmotion(static_cast<Emotion>(random(0, EMOTION_COUNT)));
        }
    }
}

void FaceAnimation::advanceFrame()
{
    leftEye.advance(blinking);
    rightEye.advance(blinking);
    mouth.advance(false);
}
