#include <unity.h>

#include "life_sim.h"

void test_block_still_life_stays_stable(void) {
    LifeSim sim;
    sim.begin();
    sim.clear();

    sim.setAlive(10, 10, true);
    sim.setAlive(11, 10, true);
    sim.setAlive(10, 11, true);
    sim.setAlive(11, 11, true);

    sim.step();

    TEST_ASSERT_TRUE(sim.isAlive(10, 10));
    TEST_ASSERT_TRUE(sim.isAlive(11, 10));
    TEST_ASSERT_TRUE(sim.isAlive(10, 11));
    TEST_ASSERT_TRUE(sim.isAlive(11, 11));
    TEST_ASSERT_EQUAL_INT(4, sim.liveCount());
}

void test_blinker_oscillates_after_one_step(void) {
    LifeSim sim;
    sim.begin();
    sim.clear();

    sim.setAlive(20, 20, true);
    sim.setAlive(21, 20, true);
    sim.setAlive(22, 20, true);

    sim.step();

    TEST_ASSERT_FALSE(sim.isAlive(20, 20));
    TEST_ASSERT_TRUE(sim.isAlive(21, 19));
    TEST_ASSERT_TRUE(sim.isAlive(21, 20));
    TEST_ASSERT_TRUE(sim.isAlive(21, 21));
    TEST_ASSERT_FALSE(sim.isAlive(22, 20));
    TEST_ASSERT_EQUAL_INT(3, sim.liveCount());
}

void test_glider_moves_down_and_right_after_four_steps(void) {
    LifeSim sim;
    sim.begin();
    sim.clear();

    sim.setAlive(2, 1, true);
    sim.setAlive(3, 2, true);
    sim.setAlive(1, 3, true);
    sim.setAlive(2, 3, true);
    sim.setAlive(3, 3, true);

    for (int i = 0; i < 4; ++i) {
        sim.step();
    }

    TEST_ASSERT_TRUE(sim.isAlive(3, 2));
    TEST_ASSERT_TRUE(sim.isAlive(4, 3));
    TEST_ASSERT_TRUE(sim.isAlive(2, 4));
    TEST_ASSERT_TRUE(sim.isAlive(3, 4));
    TEST_ASSERT_TRUE(sim.isAlive(4, 4));
    TEST_ASSERT_EQUAL_INT(5, sim.liveCount());
}

void test_cycle_preset_advances_and_resets_generation(void) {
    LifeSim sim;
    sim.begin();
    const int firstPreset = sim.presetIndex();
    sim.step();

    sim.cyclePreset();

    TEST_ASSERT_EQUAL_INT((firstPreset + 1) % LifeSim::PRESET_COUNT, sim.presetIndex());
    TEST_ASSERT_EQUAL_INT(0, sim.generation());
    TEST_ASSERT_TRUE(sim.liveCount() > 0);
}

void test_reseed_current_random_preset_changes_live_cells(void) {
    LifeSim sim;
    sim.begin();
    sim.loadPreset(LifeSim::PRESET_RANDOM);
    const uint32_t firstFingerprint = sim.fingerprint();

    sim.reseedCurrent();

    TEST_ASSERT_EQUAL_INT(LifeSim::PRESET_RANDOM, sim.presetIndex());
    TEST_ASSERT_EQUAL_INT(0, sim.generation());
    TEST_ASSERT_NOT_EQUAL(firstFingerprint, sim.fingerprint());
    TEST_ASSERT_TRUE(sim.liveCount() > 0);
}

void runLifeSimTests() {
    RUN_TEST(test_block_still_life_stays_stable);
    RUN_TEST(test_blinker_oscillates_after_one_step);
    RUN_TEST(test_glider_moves_down_and_right_after_four_steps);
    RUN_TEST(test_cycle_preset_advances_and_resets_generation);
    RUN_TEST(test_reseed_current_random_preset_changes_live_cells);
}
