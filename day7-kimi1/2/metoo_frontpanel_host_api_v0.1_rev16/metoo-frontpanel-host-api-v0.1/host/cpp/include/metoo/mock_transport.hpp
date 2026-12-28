#ifndef METOO_MOCK_TRANSPORT_HPP_INCLUDED
#define METOO_MOCK_TRANSPORT_HPP_INCLUDED

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

#include "metoo/transport.hpp"

namespace metoo {

/*
 * Synchronous, stateful test double for IUsbTransport.
 *
 * It models the Stage 7.1 holding/snapshot behavior and basic pipe/register
 * transfers. Fault injection is one-shot except short-transfer injection,
 * which remains pending until a transaction with a data phase occurs.
 */
class MockUsbTransport final : public IUsbTransport {
public:
    MockUsbTransport();
    explicit MockUsbTransport(std::vector<DeviceInfo> devices);
    ~MockUsbTransport() override = default;

    Error Enumerate(std::vector<DeviceInfo>& devices) override;
    Error Open(std::string_view serial) override;
    void Close() noexcept override;
    [[nodiscard]] bool IsOpen() const noexcept override;
    Error Transact(Transaction& transaction) override;

    [[nodiscard]] std::size_t CommandCount() const noexcept;
    [[nodiscard]] const std::vector<Command>& CommandHistory() const noexcept;
    void ClearCommandHistory();

    [[nodiscard]] std::uint32_t CommittedWireInValue(std::uint8_t endpoint) const;
    [[nodiscard]] std::size_t WireInCommitCount() const noexcept;
    [[nodiscard]] std::uint32_t LastTriggerInMask(std::uint8_t endpoint) const;
    void SetWireOutValue(std::uint8_t endpoint, std::uint32_t value);
    void SetTriggerOutValue(std::uint8_t endpoint, std::uint32_t value);

    void SetPipeOutData(std::uint8_t endpoint, std::vector<std::uint8_t> data);
    [[nodiscard]] const std::vector<std::uint8_t>& PipeInData(std::uint8_t endpoint) const;

    void SetFrontPanelEnabled(bool enabled) noexcept;
    [[nodiscard]] bool FpgaConfigured() const noexcept;
    [[nodiscard]] std::size_t ResetCount() const noexcept;
    [[nodiscard]] const std::vector<std::uint8_t>& ConfiguredBitstream() const noexcept;

    void InjectTransportError(Error error);
    void InjectResponseStatus(Error error);
    void InjectResponseSequence(std::uint32_t sequence);
    void InjectShortTransfer(std::size_t actual_bytes);

private:
    std::vector<DeviceInfo> devices_;
    bool open_ = false;
    std::vector<Command> command_history_;

    std::array<std::uint32_t, METOO_WIRE_ENDPOINT_COUNT> wire_in_staging_{};
    std::array<std::uint32_t, METOO_WIRE_ENDPOINT_COUNT> wire_in_committed_{};
    std::array<std::uint32_t, METOO_WIRE_ENDPOINT_COUNT> wire_out_live_{};
    std::array<std::uint32_t, METOO_WIRE_ENDPOINT_COUNT> wire_out_snapshot_{};
    std::array<std::uint32_t, METOO_TRIGGER_ENDPOINT_COUNT> trigger_in_last_{};
    std::array<std::uint32_t, METOO_TRIGGER_ENDPOINT_COUNT> trigger_out_live_{};
    std::array<std::uint32_t, METOO_TRIGGER_ENDPOINT_COUNT> trigger_out_snapshot_{};
    std::map<std::uint32_t, std::uint32_t> registers_;
    std::map<std::uint8_t, std::vector<std::uint8_t>> pipe_in_data_;
    std::map<std::uint8_t, std::vector<std::uint8_t>> pipe_out_data_;

    std::size_t wire_in_commit_count_ = 0;
    std::size_t reset_count_ = 0;
    bool front_panel_enabled_ = true;
    bool fpga_configured_ = false;
    std::vector<std::uint8_t> configured_bitstream_;

    std::optional<Error> injected_transport_error_;
    std::optional<Error> injected_response_status_;
    std::optional<std::uint32_t> injected_response_sequence_;
    std::optional<std::size_t> injected_short_transfer_;
};

} // namespace metoo

#endif // METOO_MOCK_TRANSPORT_HPP_INCLUDED
