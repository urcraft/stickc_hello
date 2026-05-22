#pragma once

#include <math.h>
#include <stdint.h>

class WaterSim {
public:
    static constexpr int COLS = 80;
    static constexpr int MAX_PARTICLES = 24;

    struct Particle {
        float x;
        float y;
        float vx;
        float vy;
        float life;
        bool active;
    };

    void begin(float screenHeight) {
        _screenHeight = screenHeight;
        _restY = screenHeight * 0.5f;
        _previousForce = 0.0f;
        _sloshing = 0.0f;
        _sloshingVelocity = 0.0f;
        _ripple = 0.0f;
        _rippleVelocity = 0.0f;
        _nextParticle = 0;

        for (int i = 0; i < COLS; ++i) {
            _height[i] = _restY;
            _velocity[i] = 0.0f;
        }

        for (int i = 0; i < MAX_PARTICLES; ++i) {
            _particles[i] = Particle{0.0f, 0.0f, 0.0f, 0.0f, 0.0f, false};
        }
    }

    void update(float dt, float force, float impulse) {
        if (dt <= 0.0f) {
            return;
        }
        if (dt > 0.05f) {
            dt = 0.05f;
        }

        if (force > 1.6f) force = 1.6f;
        if (force < -1.6f) force = -1.6f;

        const float forceDelta = force - _previousForce;
        _previousForce = force;

        updateWater(dt, force, forceDelta);
        updateParticles(dt);

        const float splashEnergy = fabsf(impulse) * 1.8f + fabsf(forceDelta) * 4.0f;
        if (splashEnergy > 0.35f) {
            spawnSplash(splashEnergy, force);
        }
    }

    float surfaceY(int index) const {
        if (index < 0) return _height[0];
        if (index >= COLS) return _height[COLS - 1];
        return _height[index];
    }

    float totalSpeed() const {
        float total = 0.0f;
        for (int i = 0; i < COLS; ++i) {
            total += fabsf(_velocity[i]);
        }
        return total;
    }

    float maxSurfaceBend() const {
        const float left = _height[0];
        const float right = _height[COLS - 1];
        float maxBend = 0.0f;

        for (int i = 1; i < COLS - 1; ++i) {
            const float t = (float)i / (float)(COLS - 1);
            const float line = left + (right - left) * t;
            const float bend = fabsf(_height[i] - line);
            if (bend > maxBend) {
                maxBend = bend;
            }
        }

        return maxBend;
    }

    int activeParticleCount() const {
        int total = 0;
        for (int i = 0; i < MAX_PARTICLES; ++i) {
            if (_particles[i].active) {
                ++total;
            }
        }
        return total;
    }

    const Particle& particle(int index) const {
        if (index < 0) return _particles[0];
        if (index >= MAX_PARTICLES) return _particles[MAX_PARTICLES - 1];
        return _particles[index];
    }

private:
    float _screenHeight = 135.0f;
    float _restY = 67.5f;
    float _previousForce = 0.0f;
    float _sloshing = 0.0f;
    float _sloshingVelocity = 0.0f;
    float _ripple = 0.0f;
    float _rippleVelocity = 0.0f;
    int _nextParticle = 0;
    float _height[COLS] = {};
    float _velocity[COLS] = {};
    Particle _particles[MAX_PARTICLES] = {};

    void updateWater(float dt, float force, float forceDelta) {
        const float tiltPixels = 34.0f;
        const float spring = 24.0f;
        const float wave = 92.0f;
        const float damping = 0.991f;
        const float pi = 3.14159265f;

        _sloshingVelocity += forceDelta * 150.0f;
        _rippleVelocity += forceDelta * 85.0f;
        _sloshingVelocity += -_sloshing * 18.0f * dt;
        _rippleVelocity += -_ripple * 42.0f * dt;
        _sloshingVelocity *= 0.985f;
        _rippleVelocity *= 0.972f;
        _sloshing += _sloshingVelocity * dt;
        _ripple += _rippleVelocity * dt;

        if (_sloshing > 24.0f) _sloshing = 24.0f;
        if (_sloshing < -24.0f) _sloshing = -24.0f;
        if (_ripple > 12.0f) _ripple = 12.0f;
        if (_ripple < -12.0f) _ripple = -12.0f;

        for (int i = 0; i < COLS; ++i) {
            const float t = (COLS == 1) ? 0.5f : (float)i / (float)(COLS - 1);
            const float n = t * 2.0f - 1.0f;
            const float sloshShape = sinf(2.0f * pi * t);
            const float rippleShape = sinf(5.0f * pi * t) * (1.0f - fabsf(n) * 0.35f);
            const float target = _restY + n * force * tiltPixels + sloshShape * _sloshing + rippleShape * _ripple;
            const float left = (i == 0) ? _height[i] : _height[i - 1];
            const float right = (i == COLS - 1) ? _height[i] : _height[i + 1];
            const float laplacian = left + right - _height[i] * 2.0f;

            _velocity[i] += ((target - _height[i]) * spring + laplacian * wave) * dt;
            _velocity[i] *= damping;
        }

        float average = 0.0f;
        for (int i = 0; i < COLS; ++i) {
            _height[i] += _velocity[i] * dt;
            average += _height[i];
        }

        const float volumeCorrection = average / (float)COLS - _restY;
        for (int i = 0; i < COLS; ++i) {
            _height[i] -= volumeCorrection;

            const float minY = _screenHeight * 0.12f;
            const float maxY = _screenHeight * 0.88f;
            if (_height[i] < minY) {
                _height[i] = minY;
                _velocity[i] *= -0.25f;
            } else if (_height[i] > maxY) {
                _height[i] = maxY;
                _velocity[i] *= -0.25f;
            }
        }
    }

    void updateParticles(float dt) {
        const float gravity = 85.0f;
        for (int i = 0; i < MAX_PARTICLES; ++i) {
            Particle& p = _particles[i];
            if (!p.active) {
                continue;
            }

            p.vy += gravity * dt;
            p.x += p.vx * dt;
            p.y += p.vy * dt;
            p.life -= dt;

            if (p.life <= 0.0f || p.y > _screenHeight || p.x < -6.0f || p.x > 246.0f) {
                p.active = false;
            }
        }
    }

    void spawnSplash(float energy, float force) {
        int count = 3 + (int)(energy * 2.6f);
        if (count > 10) {
            count = 10;
        }

        const bool splashRight = force >= 0.0f;
        const int startCol = splashRight ? (COLS * 7) / 8 : COLS / 8;

        for (int i = 0; i < count; ++i) {
            const int column = clampIndex(startCol + ((i * 9) % 21) - 10);
            const float x = ((float)column + 0.5f) * (240.0f / (float)COLS);
            const float spread = (float)((i % 5) - 2);
            Particle& p = _particles[_nextParticle];

            p.x = x;
            p.y = _height[column] - 1.0f;
            p.vx = force * 46.0f + spread * 14.0f;
            p.vy = -46.0f - energy * 22.0f - (float)(i % 3) * 8.0f;
            p.life = 0.46f + 0.05f * (float)(i % 4);
            p.active = true;

            _nextParticle = (_nextParticle + 1) % MAX_PARTICLES;
        }
    }

    static int clampIndex(int index) {
        if (index < 0) return 0;
        if (index >= COLS) return COLS - 1;
        return index;
    }
};
