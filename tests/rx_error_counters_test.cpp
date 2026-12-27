#include "doctest.h"

#include "net/rx_error_counters.h"

using net::RxErrorCounters;

// The bit positions mirror the vendor registers the transports pass in, so a
// changed call site cannot silently make one kind of loss invisible here.
namespace {
constexpr uint32_t kUsartOre = 1u << 3;   // USART ISR/SR ORE
constexpr uint32_t kUsartFe  = 1u << 1;   // framing
constexpr uint32_t kUsartNe  = 1u << 0;   // noise
constexpr uint32_t kUsartIdle = 1u << 4;
constexpr uint32_t kSpiOvr  = 1u << 6;
constexpr uint32_t kSpiModf = 1u << 7;
constexpr uint32_t kSpiUdr  = 1u << 8;
} // namespace

TEST_CASE("an overrun and a damaged character are counted apart")
{
    RxErrorCounters c;
    c.fold(kUsartOre, kUsartOre, kUsartFe | kUsartNe);
    CHECK(c.overruns() == 1u);
    CHECK(c.line_errors() == 0u);

    c.fold(kUsartFe, kUsartOre, kUsartFe | kUsartNe);
    CHECK(c.overruns() == 1u);
    CHECK(c.line_errors() == 1u);
}

TEST_CASE("one status word is one event, however many flags it latches")
{
    // FE and NE routinely arrive together after one corrupted burst. Counting
    // bits would multiply a single incident and make the number unreadable.
    RxErrorCounters c;
    c.fold(kUsartOre | kUsartFe | kUsartNe, kUsartOre, kUsartFe | kUsartNe);
    CHECK(c.overruns() == 1u);
    CHECK(c.line_errors() == 1u);
}

TEST_CASE("bits outside the caller's masks are ignored")
{
    // IDLE fires on every burst gap; SPI has no UDR on F4. Folding whatever the
    // status word happens to hold would drown the loss signal in normal traffic.
    RxErrorCounters c;
    c.fold(kUsartIdle, kUsartOre, kUsartFe | kUsartNe);
    CHECK(c.overruns() == 0u);
    CHECK(c.line_errors() == 0u);

    c.fold(kSpiUdr, kSpiOvr, kSpiModf);
    CHECK(c.overruns() == 0u);
    CHECK(c.line_errors() == 0u);

    c.fold(kSpiOvr | kSpiModf, kSpiOvr, kSpiModf);
    CHECK(c.overruns() == 1u);
    CHECK(c.line_errors() == 1u);
}

TEST_CASE("counters are monotonic and independent per transport")
{
    RxErrorCounters uart, spi;
    for (int i = 0; i < 7; ++i) uart.fold(kUsartOre, kUsartOre, kUsartFe | kUsartNe);
    for (int i = 0; i < 3; ++i) spi.fold(kSpiModf, kSpiOvr, kSpiModf | kSpiUdr);

    CHECK(uart.overruns() == 7u);
    CHECK(uart.line_errors() == 0u);
    CHECK(spi.overruns() == 0u);
    CHECK(spi.line_errors() == 3u);
}
