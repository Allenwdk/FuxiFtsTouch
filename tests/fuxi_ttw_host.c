// SPDX-License-Identifier: BSD-2-Clause-Patent
// Host unit tests for FuxiTapToWakeCore.h (10800x24000 fuxi coordinates) and FuxiTouchBoard.h.
#include <assert.h>
#include <stdio.h>
#include "../FuxiTapToWakeCore.h"
#include "../FuxiTouchBoard.h"

static void test_board_constants_and_clocks(void) {
    assert(FTB_SE_BASE == 0x00a90000ULL);
    assert(FTB_SPI_HZ == 12000000u);
    assert(FTB_GPIO_IRQ == 25u);
    assert(FTB_GPIO_RESET == 24u);
    assert(FTB_TLMM_SUMMARY_GIC_SPI == 208u);
    assert(FTB_VDD_MV == 1800u && FTB_AVDD_MV == 3200u);
    assert(FTB_X_MAX == 10800 && FTB_Y_MAX == 24000);
    assert(FUXI_TTW_X_MAX == FTB_X_MAX && FUXI_TTW_Y_MAX == FTB_Y_MAX);
    assert(ftb_to_pixel_x(10800) == 1080 && ftb_to_pixel_y(24000) == 2400);
    assert(ftb_tlmm_ctl(25u) == 0x0f119000ULL);
    assert(ftb_tlmm_io(24u) == 0x0f118004ULL);
    assert(ftb_tlmm_intr_status(25u) == 0x0f11900cULL);

    // GPLL0 main (600 MHz, src=1) / 6 -> hid=11 (div 6) -> 100 MHz; TCXO (19.2 MHz, src=0) -> 19.2 MHz
    const uint64_t levels[4] = {
        ftb_dfs_level_hz(0u, 0u, 0u),                     // 19.2 MHz
        ftb_dfs_level_hz((1u << 8) | 11u, 0u, 0u),        // 100 MHz
        ftb_dfs_level_hz((6u << 8) | 7u, 0u, 0u),         // 75 MHz
        ftb_dfs_level_hz((1u << 8) | 4u, 0u, 0u),         // 240 MHz
    };
    assert(levels[0] == 19200000ULL);
    assert(levels[1] == 100000000ULL);
    assert(levels[2] == 75000000ULL);
    assert(levels[3] == 240000000ULL);

    struct ftb_clock_choice ch = {0};
    assert(ftb_choose_clock(levels, 4u, 2u, FTB_SPI_HZ, &ch) == 0);
    assert(ch.level == 3u && ch.div == 10u && ch.actual_hz == 12000000ULL);
}

int main(void) {
    test_board_constants_and_clocks();

    const int32_t cx = 5400, cy = 12000;
    fuxi_ttw_state_t st;
    fuxi_ttw_init(&st, 1u);

    // 1. Awake touches pass through normally.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 1000000000ULL) == FUXI_TTW_PASS_THROUGH);
    assert(st.wake_pulses == 0u);
    assert(st.suppressed_reports == 0u);

    // 2. Display sleeps while a finger is still touching; lifting it does not wake.
    fuxi_ttw_on_display_power(&st, 0u, 2000000000ULL, 1u);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 1u, cx, cy, 2100000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 2200000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    // 3. Tap inside 600 ms grace period after sleep is suppressed.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 2500000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 2560000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    // 4. Horizontal and vertical swipes exceeding fuxi slop (540 X / 1200 Y) are rejected.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 2700000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 1u, cx + 700, cy, 2750000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 2800000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 2850000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 1u, cx, cy + 1400, 2900000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 2940000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    // 5. Long press (> 300 ms) is rejected.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 3000000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 1u, cx, cy, 3200000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 3400000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    // 6. Bezel/edge touches on all 4 edges of 10800x24000 are rejected.
    const int32_t edges[4][2] = { {200, cy}, {10600, cy}, {cx, 500}, {cx, 23500} };
    for (unsigned i = 0; i < 4u; ++i) {
        const uint64_t t = 3500000000ULL + i * 100000000ULL;
        assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, edges[i][0], edges[i][1], t) == FUXI_TTW_SUPPRESS);
        assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, t + 60000000ULL) == FUXI_TTW_SUPPRESS);
    }
    assert(st.wake_pulses == 0u);

    // 7. Multi-finger / palm touch (0->1->2->1->0) is rejected.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 4000000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 2u, cx, cy, 4030000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 2u, 1u, cx, cy, 4060000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 4090000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    // 8. Ultra-brief 5 ms brush is rejected (< 15 ms).
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 4150000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 4155000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    // 9. Clean stationary single-finger tap in lower portrait region (y=21500, valid on 24000 panel) wakes on lift.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, 21500, 4200000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 1u, cx + 100, 21400, 4235000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 4270000000ULL) == FUXI_TTW_WAKE);
    assert(st.wake_pulses == 1u);

    // 10. Second tap inside 1200 ms debounce does NOT double-wake.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 4600000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 4660000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 1u);

    // 11. After 1200 ms cooldown, a fresh tap wakes again.
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 5600000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 5680000000ULL) == FUXI_TTW_WAKE);
    assert(st.wake_pulses == 2u);

    // 12. Display wakes -> normal multitouch resumes immediately.
    fuxi_ttw_on_display_power(&st, 1u, 5700000000ULL, 0u);
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 5800000000ULL) == FUXI_TTW_PASS_THROUGH);

    // 13. Disabled mode suppresses asleep touches without waking.
    fuxi_ttw_init(&st, 0u);
    fuxi_ttw_on_display_power(&st, 0u, 1000000000ULL, 0u);
    assert(fuxi_ttw_on_touch_xy(&st, 0u, 1u, cx, cy, 3000000000ULL) == FUXI_TTW_SUPPRESS);
    assert(fuxi_ttw_on_touch_xy(&st, 1u, 0u, 0, 0, 3080000000ULL) == FUXI_TTW_SUPPRESS);
    assert(st.wake_pulses == 0u);

    printf("fuxi_ttw_host: PASS\n");
    return 0;
}
