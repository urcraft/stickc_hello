#pragma once

#include <stdint.h>

class LifeSim {
public:
    static constexpr int COLS = 80;
    static constexpr int ROWS = 45;
    static constexpr int PRESET_COUNT = 5;

    enum Preset {
        PRESET_GLIDER = 0,
        PRESET_SPACESHIP = 1,
        PRESET_PULSAR = 2,
        PRESET_GLIDER_GUN = 3,
        PRESET_RANDOM = 4
    };

    void begin() {
        _preset = PRESET_GLIDER;
        _generation = 0;
        _randomSeed = 0xC0FFEE21u;
        loadPreset(PRESET_GLIDER);
    }

    void clear() {
        clearCells();
        _generation = 0;
    }

    void step() {
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                const int neighbors = liveNeighborCount(x, y);
                const bool alive = _cells[y][x];
                _next[y][x] = alive ? (neighbors == 2 || neighbors == 3) : (neighbors == 3);
            }
        }

        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                _cells[y][x] = _next[y][x];
            }
        }

        ++_generation;
    }

    bool isAlive(int x, int y) const {
        if (x < 0 || x >= COLS || y < 0 || y >= ROWS) {
            return false;
        }
        return _cells[y][x];
    }

    void setAlive(int x, int y, bool alive) {
        if (x < 0 || x >= COLS || y < 0 || y >= ROWS) {
            return;
        }
        _cells[y][x] = alive;
    }

    int liveCount() const {
        int total = 0;
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                if (_cells[y][x]) {
                    ++total;
                }
            }
        }
        return total;
    }

    int generation() const {
        return _generation;
    }

    int presetIndex() const {
        return _preset;
    }

    const char* presetName() const {
        switch (_preset) {
            case PRESET_GLIDER:
                return "Glider";
            case PRESET_SPACESHIP:
                return "Spaceship";
            case PRESET_PULSAR:
                return "Pulsar";
            case PRESET_GLIDER_GUN:
                return "Glider Gun";
            case PRESET_RANDOM:
                return "Random";
            default:
                return "Life";
        }
    }

    void loadPreset(Preset preset) {
        _preset = sanitizePreset((int)preset);
        _generation = 0;
        clearCells();

        switch (_preset) {
            case PRESET_GLIDER:
                loadGlider();
                break;
            case PRESET_SPACESHIP:
                loadSpaceship();
                break;
            case PRESET_PULSAR:
                loadPulsar();
                break;
            case PRESET_GLIDER_GUN:
                loadGliderGun();
                break;
            case PRESET_RANDOM:
                loadRandom(_randomSeed);
                break;
            default:
                loadGlider();
                break;
        }
    }

    void loadPresetIndex(int preset) {
        loadPreset((Preset)sanitizePreset(preset));
    }

    void cyclePreset() {
        loadPresetIndex((_preset + 1) % PRESET_COUNT);
    }

    void reseedCurrent() {
        if (_preset == PRESET_RANDOM) {
            _randomSeed = nextRandom(_randomSeed + 0x9E3779B9u);
        }
        loadPreset((Preset)_preset);
    }

    uint32_t fingerprint() const {
        uint32_t hash = 2166136261u;
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                hash ^= _cells[y][x] ? (uint32_t)(x + 1 + y * COLS) : 0x5A5A5A5Au;
                hash *= 16777619u;
            }
        }
        return hash;
    }

private:
    bool _cells[ROWS][COLS] = {};
    bool _next[ROWS][COLS] = {};
    int _preset = PRESET_GLIDER;
    int _generation = 0;
    uint32_t _randomSeed = 0xC0FFEE21u;

    void clearCells() {
        for (int y = 0; y < ROWS; ++y) {
            for (int x = 0; x < COLS; ++x) {
                _cells[y][x] = false;
                _next[y][x] = false;
            }
        }
    }

    int liveNeighborCount(int x, int y) const {
        int total = 0;
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dy == 0) {
                    continue;
                }
                if (isAlive(x + dx, y + dy)) {
                    ++total;
                }
            }
        }
        return total;
    }

    void placePattern(int originX, int originY, const int pattern[][2], int count) {
        for (int i = 0; i < count; ++i) {
            setAlive(originX + pattern[i][0], originY + pattern[i][1], true);
        }
    }

    void loadGlider() {
        static const int pattern[][2] = {
            {1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}
        };
        placePattern(6, 5, pattern, (int)(sizeof(pattern) / sizeof(pattern[0])));
    }

    void loadSpaceship() {
        static const int pattern[][2] = {
            {1, 0}, {4, 0},
            {0, 1},
            {0, 2}, {4, 2},
            {0, 3}, {1, 3}, {2, 3}, {3, 3}
        };
        placePattern(5, ROWS / 2 - 2, pattern, (int)(sizeof(pattern) / sizeof(pattern[0])));
    }

    void loadPulsar() {
        static const int pattern[][2] = {
            {2, 0}, {3, 0}, {4, 0}, {8, 0}, {9, 0}, {10, 0},
            {0, 2}, {5, 2}, {7, 2}, {12, 2},
            {0, 3}, {5, 3}, {7, 3}, {12, 3},
            {0, 4}, {5, 4}, {7, 4}, {12, 4},
            {2, 5}, {3, 5}, {4, 5}, {8, 5}, {9, 5}, {10, 5},
            {2, 7}, {3, 7}, {4, 7}, {8, 7}, {9, 7}, {10, 7},
            {0, 8}, {5, 8}, {7, 8}, {12, 8},
            {0, 9}, {5, 9}, {7, 9}, {12, 9},
            {0, 10}, {5, 10}, {7, 10}, {12, 10},
            {2, 12}, {3, 12}, {4, 12}, {8, 12}, {9, 12}, {10, 12}
        };
        placePattern(COLS / 2 - 6, ROWS / 2 - 6, pattern, (int)(sizeof(pattern) / sizeof(pattern[0])));
    }

    void loadGliderGun() {
        static const int pattern[][2] = {
            {24, 0},
            {22, 1}, {24, 1},
            {12, 2}, {13, 2}, {20, 2}, {21, 2}, {34, 2}, {35, 2},
            {11, 3}, {15, 3}, {20, 3}, {21, 3}, {34, 3}, {35, 3},
            {0, 4}, {1, 4}, {10, 4}, {16, 4}, {20, 4}, {21, 4},
            {0, 5}, {1, 5}, {10, 5}, {14, 5}, {16, 5}, {17, 5}, {22, 5}, {24, 5},
            {10, 6}, {16, 6}, {24, 6},
            {11, 7}, {15, 7},
            {12, 8}, {13, 8}
        };
        placePattern(3, ROWS / 2 - 5, pattern, (int)(sizeof(pattern) / sizeof(pattern[0])));
    }

    void loadRandom(uint32_t seed) {
        uint32_t state = seed;
        for (int y = 1; y < ROWS - 1; ++y) {
            for (int x = 1; x < COLS - 1; ++x) {
                state = nextRandom(state);
                _cells[y][x] = (state & 0x07u) < 2u;
            }
        }
    }

    static int sanitizePreset(int preset) {
        if (preset < 0) {
            return PRESET_GLIDER;
        }
        if (preset >= PRESET_COUNT) {
            return PRESET_GLIDER;
        }
        return preset;
    }

    static uint32_t nextRandom(uint32_t state) {
        if (state == 0u) {
            state = 0xA341316Cu;
        }
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
};
