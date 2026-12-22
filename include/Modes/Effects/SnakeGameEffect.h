#pragma once

#include "Modes/ModeEffect.h"

class SnakeGameEffect : public IModeEffect {
public:
    void begin(EffectState &state) override {
        SnakeState &snake = state.data.snake;
        snake.length = 1;
        snake.growth = START_LENGTH - 1;
        snake.ending = 0;
        snake.body[0] = {static_cast<uint8_t>(state.rows / 2),
                         static_cast<uint8_t>(state.cols / 2)};
        placeFood(state);
    }

    void step(EffectState &state, const EffectSettings &) override {
        SnakeState &snake = state.data.snake;
        if (snake.ending > 0) {
            snake.ending--;
            if (snake.ending == 0) {
                begin(state);
            }
            return;
        }

        GridCell next;
        if (snake.length >= longest(state) || !chooseMove(state, next)) {
            snake.ending = ENDING_FRAMES;
            return;
        }

        moveTo(snake, next);
        if (next == snake.food) {
            snake.growth++;
            placeFood(state);
        }
    }

    HsbColor color(const EffectState &state, uint8_t row, uint8_t col,
                   const EffectSettings &settings) const override {
        const SnakeState &snake = state.data.snake;
        const GridCell cell = {row, col};
        const float brightness =
            settings.brightness *
            (snake.ending > 0 ? snake.ending / static_cast<float>(ENDING_FRAMES)
                              : 1.f);

        for (uint8_t i = 0; i < snake.length; i++) {
            if (snake.body[i] == cell) {
                return HsbColor(1.f / 3.f, i == 0 ? 0.3f : 1.f,
                                brightness * (1.f - 0.75f * i / snake.length));
            }
        }
        if (snake.food == cell) {
            return HsbColor(0.f, 1.f, brightness);
        }
        return HsbColor(0.f, 0.f, 0.f);
    }

    static uint8_t longest(const EffectState &state) {
        const uint16_t half =
            static_cast<uint16_t>(state.rows) * state.cols / 2;
        return half < MAX_SNAKE_LENGTH ? static_cast<uint8_t>(half)
                                       : MAX_SNAKE_LENGTH;
    }

private:
    enum : uint8_t { START_LENGTH = 4, ENDING_FRAMES = 12, DIRECTIONS = 4 };
    enum : uint16_t { DEAD_END_PENALTY = 1000 };

    static bool chooseMove(const EffectState &state, GridCell &best) {
        const SnakeState &snake = state.data.snake;
        uint16_t bestCost = UINT16_MAX;

        for (uint8_t direction = 0; direction < DIRECTIONS; direction++) {
            const GridCell next = neighbour(snake.body[0], direction);
            if (!isFree(state, next)) {
                continue;
            }
            const uint16_t cost =
                distance(next, snake.food) +
                (hasExit(state, next) ? 0u : DEAD_END_PENALTY);
            if (cost < bestCost) {
                bestCost = cost;
                best = next;
            }
        }
        return bestCost != UINT16_MAX;
    }

    static void moveTo(SnakeState &snake, const GridCell &next) {
        if (snake.growth > 0 && snake.length < MAX_SNAKE_LENGTH) {
            snake.growth--;
            snake.length++;
        }
        for (uint8_t i = snake.length - 1; i > 0; i--) {
            snake.body[i] = snake.body[i - 1];
        }
        snake.body[0] = next;
    }

    static void placeFood(EffectState &state) {
        SnakeState &snake = state.data.snake;
        const uint16_t cells = static_cast<uint16_t>(state.rows) * state.cols;
        const uint16_t start = static_cast<uint16_t>(random(cells));

        for (uint16_t i = 0; i < cells; i++) {
            const uint16_t index = (start + i) % cells;
            const GridCell cell = {static_cast<uint8_t>(index / state.cols),
                                   static_cast<uint8_t>(index % state.cols)};
            if (!isBody(snake, cell, snake.length)) {
                snake.food = cell;
                return;
            }
        }
    }

    static GridCell neighbour(const GridCell &cell, uint8_t direction) {
        static const int8_t ROW_STEP[DIRECTIONS] = {-1, 0, 1, 0};
        static const int8_t COL_STEP[DIRECTIONS] = {0, 1, 0, -1};
        return {static_cast<uint8_t>(cell.row + ROW_STEP[direction]),
                static_cast<uint8_t>(cell.col + COL_STEP[direction])};
    }

    static bool hasExit(const EffectState &state, const GridCell &cell) {
        for (uint8_t direction = 0; direction < DIRECTIONS; direction++) {
            if (isFree(state, neighbour(cell, direction))) {
                return true;
            }
        }
        return false;
    }

    static bool isFree(const EffectState &state, const GridCell &cell) {
        const SnakeState &snake = state.data.snake;
        const bool tailMovesAway = snake.growth == 0;
        const uint8_t blocking =
            tailMovesAway ? snake.length - 1 : snake.length;
        return cell.row < state.rows && cell.col < state.cols &&
               !isBody(snake, cell, blocking);
    }

    static bool isBody(const SnakeState &snake, const GridCell &cell,
                       uint8_t length) {
        for (uint8_t i = 0; i < length; i++) {
            if (snake.body[i] == cell) {
                return true;
            }
        }
        return false;
    }

    static uint16_t distance(const GridCell &a, const GridCell &b) {
        const uint8_t rows = a.row > b.row ? a.row - b.row : b.row - a.row;
        const uint8_t cols = a.col > b.col ? a.col - b.col : b.col - a.col;
        return static_cast<uint16_t>(rows) + cols;
    }
};
