#pragma once

#include <stdint.h>

class TransitionPreview {
public:
    static const uint32_t SettleMs = 1500;
    static const uint32_t HoldMs = 2500;

    void playOnce(uint32_t now) {
        if (m_cycle) {
            return;
        }
        m_once = true;
        m_captured = false;
        m_sawAnimation = false;
        m_settled = false;
        m_startedAt = now;
    }

    void setTimeCycle(bool enabled) {
        if (enabled == m_cycle) {
            return;
        }
        if (!enabled) {
            m_restore = m_captured;
        }
        m_cycle = enabled;
        m_once = false;
        m_captured = false;
    }

    bool timeCycle() const { return m_cycle; }
    bool active() const { return m_cycle || m_once; }

    void apply(uint8_t &hour, uint8_t &minute, uint8_t second, uint8_t step,
               bool animating, uint32_t now) {
        if (!active()) {
            restoreRealTime(hour, minute);
            return;
        }

        if (!m_captured) {
            capture(hour, minute, second);
            if (m_once) {
                advance(step);
            }
        }

        if (m_cycle) {
            if (!animating && ((second % 2) == 0) && (second != m_lastSecond)) {
                advance(step);
            }
            m_lastSecond = second;
        } else if (onceFinished(animating, now)) {
            m_once = false;
            m_restore = true;
            restoreRealTime(hour, minute);
            return;
        }

        hour = m_hour;
        minute = m_minute;
    }

private:
    void capture(uint8_t hour, uint8_t minute, uint8_t second) {
        m_realHour = hour;
        m_realMinute = minute;
        m_hour = hour;
        m_minute = minute;
        m_lastSecond = second;
        m_captured = true;
        m_restore = false;
    }

    void advance(uint8_t step) {
        m_minute += step;
        while (m_minute >= 60) {
            m_minute -= 60;
            m_hour = (m_hour + 1) % 24;
        }
    }

    bool onceFinished(bool animating, uint32_t now) {
        if (animating) {
            m_sawAnimation = true;
            return false;
        }
        if (!m_settled && (m_sawAnimation || (now - m_startedAt >= SettleMs))) {
            m_settled = true;
            m_settledAt = now;
        }
        return m_settled && (now - m_settledAt >= HoldMs);
    }

    void restoreRealTime(uint8_t &hour, uint8_t &minute) {
        if (!m_restore) {
            return;
        }
        m_restore = false;
        hour = m_realHour;
        minute = m_realMinute;
    }

    bool m_once = false;
    bool m_cycle = false;
    bool m_captured = false;
    bool m_restore = false;
    bool m_sawAnimation = false;
    bool m_settled = false;
    uint32_t m_startedAt = 0;
    uint32_t m_settledAt = 0;
    uint8_t m_hour = 0;
    uint8_t m_minute = 0;
    uint8_t m_realHour = 0;
    uint8_t m_realMinute = 0;
    uint8_t m_lastSecond = 0;
};

extern TransitionPreview transitionPreview;
