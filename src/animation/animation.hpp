#pragma once

// Emotion order matches the order of frames in the image array
enum class emotion
{
    NEUTRAL,
    HAPPY,
    SAD,
    SURPRISED,
    SLEEPY,
    ANGRY,
    EMOTION_COUNT
};

struct face_shape
{
    void advance(bool closing);
    void set_target(float center_x, float center_y, float width, float height);
    void snap_to_target();

    float height = 0;
    float open_height = 0;
    float width = 0;
    float x = 0;
    float y = 0;

    float target_height = 0;
    float target_width = 0;
    float target_x = 0;
    float target_y = 0;
};

struct head_pose
{
    float pitch_degrees = 0;
    float yaw_degrees = 0;
};

class face_animation
{
public:
    void advance_frame();
    void begin();
    void update_behavior(unsigned long now);

private:
    void set_emotion(emotion next);
    void update_blink(unsigned long now);
    void update_head_pose(unsigned long now);

public:
    bool m_blinking = false;
    emotion m_emotion = emotion::NEUTRAL;
    face_shape m_left_eye;
    face_shape m_mouth;
    head_pose m_pose;
    face_shape m_right_eye;

private:
    unsigned long m_blink_interval = 3000;
    unsigned long m_last_blink_time = 0;

    unsigned long m_emotion_interval = 3200;
    unsigned long m_last_emotion_time = 0;

    head_pose m_turn_from;
    unsigned long m_turn_interval = 900;
    unsigned long m_turn_started = 0;
    head_pose m_turn_to;
};
