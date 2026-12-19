#pragma once

#include "common/bytes.h"

#include <cstdint>
#include <string>
#include <vector>

// The boundary between the diagnostic code and a CAN adapter.
//
// A transport carries ISO 15765 (ISO-TP) diagnostic messages: the caller sends a payload to a
// request CAN ID and receives whole reassembled payloads from a reply CAN ID. Splitting long
// messages into CAN frames and the flow control between them happens behind this interface.
// J2534 adapters do that in the adapter; a SocketCAN or custom USB/CAN transport would use the
// kernel's can-isotp or its own ISO-TP code. Nothing above this interface knows which one it is.
namespace transport
{
    struct Message
    {
        uint32_t id = 0;        // sending: the request CAN ID; receiving: the reply CAN ID
        common::Bytes payload;  // empty = a transmit echo or other indication, not a reply
    };

    using FilterId = int;
    constexpr FilterId kNoFilter = -1;

    struct ChannelConfig
    {
        uint32_t bitrate = 500000;
    };

    class ITransport
    {
    public:
        virtual ~ITransport() = default;

        // --- the adapter itself ---
        virtual bool openDevice() = 0;
        virtual void closeDevice() = 0;            // also closes the channel
        virtual std::string firmwareVersion() const = 0;

        // --- one ISO-TP capable CAN channel on the adapter ---
        virtual bool openChannel(const ChannelConfig& config) = 0;
        virtual void closeChannel() = 0;           // also drops every filter
        virtual bool isChannelOpen() const = 0;

        // Lets replies from replyId through; requestId is where flow control frames go.
        virtual FilterId addReplyFilter(uint32_t requestId, uint32_t replyId) = 0;
        virtual void removeFilter(FilterId id) = 0;

        virtual bool send(const Message& message) = 0;

        // Appends up to maxMessages to `out` (cleared first). Returns false only on a real error;
        // a timeout with nothing received is a success with an empty `out`.
        virtual bool receive(std::vector<Message>& out, size_t maxMessages, int timeoutMs) = 0;

        // Status code and text of the most recent failure.
        virtual long lastStatus() const = 0;
        virtual std::string lastError() const = 0;
    };
}
