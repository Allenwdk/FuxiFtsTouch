// SPDX-License-Identifier: BSD-2-Clause-Patent
// Self-contained SM8550 QUP1 SE4 board constants and pure clock/GPIO helpers for Xiaomi 13 (fuxi) FTM5 SPI touch.
// Pure header: performs no MMIO directly.
#ifndef FUXI_TOUCH_BOARD_H
#define FUXI_TOUCH_BOARD_H
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// ---- QUP1 SE4 & Apps SMMU ----
#define FTB_QUP_WRAPPER_BASE     0x00ac0000ULL
#define FTB_QUP_WRAPPER_SIZE     0x00002000ULL
#define FTB_SE_BASE              0x00a90000ULL
#define FTB_SE_SIZE              0x00004000ULL
#define FTB_QUP_SMMU_SID         0xa3u
#define FTB_SE_GIC_SPI           357u
#define FTB_APPS_SMMU_BASE       0x15000000ULL
#define FTB_APPS_SMMU_SIZE       0x000d0000ULL

// ---- SM8550 GCC clocks for QUP1 SE4 ----
#define FTB_GCC_BASE             0x00100000ULL
#define FTB_GCC_GPLL0_MODE       0x00000u
#define FTB_GCC_VOTE_ENABLE      0x52008u
#define FTB_GCC_GPLL0_ENABLE     0x52018u
#define FTB_VOTE_WRAP1_CORE_2X   (1u << 18)
#define FTB_VOTE_WRAP1_CORE      (1u << 19)
#define FTB_VOTE_WRAP1_M_AHB     (1u << 20)
#define FTB_VOTE_WRAP1_S_AHB     (1u << 21)
#define FTB_VOTE_WRAP1_S4        (1u << 26)
#define FTB_VOTE_ALL             (FTB_VOTE_WRAP1_CORE_2X | FTB_VOTE_WRAP1_CORE | FTB_VOTE_WRAP1_M_AHB | FTB_VOTE_WRAP1_S_AHB | FTB_VOTE_WRAP1_S4)
#define FTB_HALT_CORE_2X         0x23294u
#define FTB_HALT_CORE            0x23284u
#define FTB_HALT_M_AHB           0x2327cu
#define FTB_HALT_S_AHB           0x23280u
#define FTB_HALT_S4              0x184e4u
#define FTB_CBCR_CLK_OFF         (1u << 31)
#define FTB_S4_RCG               0x184f0u
#define FTB_RCG_PERF_CFG(l)      (0x1cu + 4u * (l))
#define FTB_RCG_PERF_M(l)        (0x5cu + 4u * (l))
#define FTB_RCG_PERF_N(l)        (0x9cu + 4u * (l))
#define FTB_DFS_LEVELS           8u

// ---- SPI parameters ----
#define FTB_SPI_MODE             0u
#define FTB_SPI_HZ               12000000u
#define FTB_SPI_CS_DELAY_US      10u
#define FTB_SPI_4WIRE            1u

// ---- TLMM GPIO ----
#define FTB_TLMM_GPIO_BASE       0x0f100000ULL
#define FTB_GPIO_STRIDE          0x1000u
#define FTB_GPIO_SPI_MISO        44u
#define FTB_GPIO_SPI_MOSI        45u
#define FTB_GPIO_SPI_CLK         46u
#define FTB_GPIO_SPI_CS          47u
#define FTB_FUNC_QUP1_SE4        1u
#define FTB_GPIO_IRQ             25u
#define FTB_GPIO_RESET           24u
#define FTB_TLMM_SUMMARY_GIC_SPI 208u
#define FTB_GPIO_IRQ_PDC_PIN     57u
#define FTB_GPIO_IRQ_PDC_GIC_SPI 537u
#define FTB_TLMM_INTR_STATUS_OFF 0x0cu

static inline uint64_t ftb_tlmm_ctl(unsigned gpio) { return FTB_TLMM_GPIO_BASE + (uint64_t)gpio * FTB_GPIO_STRIDE; }
static inline uint64_t ftb_tlmm_io(unsigned gpio) { return ftb_tlmm_ctl(gpio) + 4u; }
static inline uint64_t ftb_tlmm_intr_status(unsigned gpio) { return ftb_tlmm_ctl(gpio) + FTB_TLMM_INTR_STATUS_OFF; }

// ---- RPMh VRM power rails (L12B 1.8V + L6M 3.2V) ----
#define FTB_VDD_RPMH_RESOURCE    "ldob12"
#define FTB_VDD_RPMH_ADDR        0x40900u
#define FTB_VDD_MV               1800u
#define FTB_AVDD_RPMH_RESOURCE   "ldom6"
#define FTB_AVDD_RPMH_ADDR       0x41b00u
#define FTB_AVDD_MV              3200u
#define FTB_VRM_REG_VOLTAGE      0x0u
#define FTB_VRM_REG_ENABLE       0x4u
#define FTB_VRM_REG_MODE         0x8u
#define FTB_VRM_MODE_HPM         7u
#define FTB_POWER_SETTLE_MS      3u

struct ftb_rpmh_cmd { uint32_t addr, data; };
static const struct ftb_rpmh_cmd ftb_power_on_cmds[] = {
    { FTB_VDD_RPMH_ADDR + FTB_VRM_REG_VOLTAGE, FTB_VDD_MV },
    { FTB_VDD_RPMH_ADDR + FTB_VRM_REG_MODE,    FTB_VRM_MODE_HPM },
    { FTB_VDD_RPMH_ADDR + FTB_VRM_REG_ENABLE,  1u },
    { FTB_AVDD_RPMH_ADDR + FTB_VRM_REG_VOLTAGE, FTB_AVDD_MV },
    { FTB_AVDD_RPMH_ADDR + FTB_VRM_REG_ENABLE,  1u },
};

// ---- Coordinate space (10x super-resolution on 1440x3200 nuwa panel) & FOD region ----
#define FTB_X_MAX                14400
#define FTB_Y_MAX                32000
#define FTB_SCALE                10
#define FTB_FOD_X                5865
#define FTB_FOD_Y                24075
#define FTB_FOD_SIZE             2670

static inline int ftb_to_pixel_x(int x) { return x / FTB_SCALE; }
static inline int ftb_to_pixel_y(int y) { return y / FTB_SCALE; }

// ---- Controller identity ----
#define FTB_CHIP_ID0             0x36u
#define FTB_CHIP_ID1             0x40u
#define FTB_FW_FILE              "st_fts_l1.ftb"
#define FTB_TP_VENDOR            0x38u

// ---- SM8550 QUP1 SE4 DFS clock helpers ----
static inline uint64_t ftb_src_hz(unsigned sel) {
    return sel == 0u ? 19200000ULL : sel == 1u ? 600000000ULL : sel == 6u ? 300000000ULL : 0ULL;
}

static inline uint64_t ftb_calc_rate(uint64_t prate, uint32_t m, uint32_t n, unsigned mode, unsigned hid) {
    if (hid) { prate *= 2ULL; prate /= (uint64_t)(hid + 1u); }
    if (mode && n) { prate *= m; prate /= n; }
    return prate;
}

static inline uint64_t ftb_dfs_level_hz(uint32_t cfg, uint32_t mreg, uint32_t nreg) {
    const unsigned src = (cfg >> 8) & 7u;
    const unsigned mode = (cfg >> 12) & 3u;
    const unsigned hid = cfg & 0x1fu;
    uint32_t m = 0u, n = 0u;
    if (mode) {
        m = mreg & 0xffffu;
        n = ((~nreg) & 0xffffu) + m;
    }
    return ftb_calc_rate(ftb_src_hz(src), m, n, mode, hid);
}

struct ftb_clock_choice {
    unsigned level;
    unsigned div;
    uint64_t sclk_hz;
    uint64_t actual_hz;
};

static inline int ftb_choose_clock(const uint64_t *level_hz, unsigned n, unsigned os, unsigned target,
                                   struct ftb_clock_choice *out) {
    if (!level_hz || !out || !os || !target) return -1;
    int found = 0;
    for (unsigned l = 0; l < n; ++l) {
        const uint64_t f = level_hz[l];
        if (!f) continue;
        uint64_t d = (f + (uint64_t)os * target - 1ULL) / ((uint64_t)os * target);
        if (d < 1ULL) d = 1ULL;
        if (d > 0xfffULL) continue;
        const uint64_t actual = f / ((uint64_t)os * d);
        if (actual > target) continue;
        if (!found || actual > out->actual_hz || (actual == out->actual_hz && d < out->div)) {
            out->level = l;
            out->div = (unsigned)d;
            out->sclk_hz = f;
            out->actual_hz = actual;
            found = 1;
        }
    }
    return found ? 0 : -1;
}

#ifdef __cplusplus
}
#endif
#endif // FUXI_TOUCH_BOARD_H
