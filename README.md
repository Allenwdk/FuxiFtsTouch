# FuxiFtsTouch

Pure-kernel ST FingerTip FTM5 SPI touch driver for Xiaomi 13 (`fuxi`, SM8550 QUP1 SE4 `0x00a90000`, 12 MHz SPI, IRQ GPIO 25 / GIC SPI 208, RST GPIO 24, `L6M` 3.2V / `L12B` 1.8V).
Includes the FTM5 protocol core, contact tracker, 16 KiB page-safe MMIO/DMA probe, and native `10800x24000` Tap-to-Wake state machine.
Run host unit tests with `clang -Wall -Wextra -Werror -fsanitize=address,undefined`.
