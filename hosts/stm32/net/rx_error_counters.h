#ifndef NET_RX_ERROR_COUNTERS_H
#define NET_RX_ERROR_COUNTERS_H

#include <cstdint>

namespace net {

/**
 * @brief Splits a latched peripheral status word into the two kinds of receive loss.
 *
 * An overrun means bytes arrived faster than this side could store them, so the
 * remedy is to drain sooner or run slower. A line error means the characters
 * themselves were damaged (framing and noise on a UART, mode fault and underrun
 * on SPI), so the remedy is the wiring or the rate tier. One combined counter
 * cannot tell those two bench situations apart.
 *
 * Only the bits the caller names are examined, so each transport keeps its own
 * register layout and the tally stays testable without a board.
 */
class RxErrorCounters {
public:
    /** @brief Count one status word before its flags get cleared. */
    void fold(uint32_t status, uint32_t overrun_bits, uint32_t line_bits) noexcept
    {
        if (status & overrun_bits) ++overruns_;
        if (status & line_bits)    ++line_errors_;
    }

    /** @brief Receiver overruns seen since boot. */
    uint32_t overruns() const noexcept { return overruns_; }

    /** @brief Damaged-character events seen since boot. */
    uint32_t line_errors() const noexcept { return line_errors_; }

private:
    uint32_t overruns_    = 0;
    uint32_t line_errors_ = 0;
};

} // namespace net

#endif // NET_RX_ERROR_COUNTERS_H
