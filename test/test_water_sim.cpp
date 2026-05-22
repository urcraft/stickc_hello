#include <unity.h>

#include "water_sim.h"

void test_initial_fill_is_half_screen(void) {
    WaterSim sim;
    sim.begin(135.0f);

    for (int i = 0; i < WaterSim::COLS; ++i) {
        TEST_ASSERT_FLOAT_WITHIN(0.001f, 67.5f, sim.surfaceY(i));
    }
}

void test_tilt_creates_opposite_surface_heights(void) {
    WaterSim sim;
    sim.begin(135.0f);

    for (int i = 0; i < 30; ++i) {
        sim.update(0.016f, 1.0f, 0.0f);
    }

    TEST_ASSERT_TRUE(sim.surfaceY(0) < sim.surfaceY(WaterSim::COLS - 1));
}

void test_damping_reduces_motion_without_force(void) {
    WaterSim sim;
    sim.begin(135.0f);
    sim.update(0.016f, 1.0f, 0.0f);

    float before = sim.totalSpeed();
    for (int i = 0; i < 80; ++i) {
        sim.update(0.016f, 0.0f, 0.0f);
    }

    TEST_ASSERT_TRUE(sim.totalSpeed() < before);
}

void test_sharp_acceleration_spawns_capped_particles(void) {
    WaterSim sim;
    sim.begin(135.0f);

    for (int i = 0; i < 60; ++i) {
        sim.update(0.016f, 0.0f, 5.0f);
    }

    TEST_ASSERT_TRUE(sim.activeParticleCount() > 0);
    TEST_ASSERT_TRUE(sim.activeParticleCount() <= WaterSim::MAX_PARTICLES);
}

void test_moderate_tilt_change_creates_visible_wave_bend(void) {
    WaterSim sim;
    sim.begin(135.0f);

    for (int i = 0; i < 8; ++i) {
        sim.update(0.016f, 1.2f, 0.2f);
    }
    for (int i = 0; i < 8; ++i) {
        sim.update(0.016f, -1.2f, 0.2f);
    }

    TEST_ASSERT_TRUE(sim.maxSurfaceBend() > 2.0f);
}

void test_normal_hand_motion_spawns_droplets(void) {
    WaterSim sim;
    sim.begin(135.0f);

    sim.update(0.016f, 0.8f, 0.45f);

    TEST_ASSERT_TRUE(sim.activeParticleCount() > 0);
}

void runWaterSimTests() {
    RUN_TEST(test_initial_fill_is_half_screen);
    RUN_TEST(test_tilt_creates_opposite_surface_heights);
    RUN_TEST(test_damping_reduces_motion_without_force);
    RUN_TEST(test_sharp_acceleration_spawns_capped_particles);
    RUN_TEST(test_moderate_tilt_change_creates_visible_wave_bend);
    RUN_TEST(test_normal_hand_motion_spawns_droplets);
}
