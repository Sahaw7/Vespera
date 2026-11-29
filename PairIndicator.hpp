#pragma once
class PairIndicator
{
public:
    void begin();
    void update(unsigned long now, bool paired);

private:
    bool wasPaired = false;
    bool flashing = false;
    unsigned long started = 0;
};
