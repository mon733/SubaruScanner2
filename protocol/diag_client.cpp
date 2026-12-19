#include "protocol/diag_client.h"

#include "protocol/obd2.h"
#include "protocol/uds.h"

#include <chrono>

namespace protocol
{
    namespace
    {
        using Clock = std::chrono::steady_clock;

        constexpr int kReceiveBatch = 10;       // frames read per receive call while waiting
        constexpr int kReceiveWaitMs = 50;      // how long one receive call may block

        bool isBuiltInPair(uint32_t requestId, uint32_t replyId)
        {
            return (requestId == obd2::kEngineRequest && replyId == obd2::kEngineReply) ||
                   (requestId == obd2::kTransmissionRequest && replyId == obd2::kTransmissionReply);
        }
    }

    DiagClient::DiagClient(transport::ITransport& transport)
        : transport_(transport)
    {
    }

    void DiagClient::notify(const std::string& text) const
    {
        if (notifier_)
            notifier_(text);
    }

    // --- connection ----------------------------------------------------------------------

    bool DiagClient::openDevice()
    {
        return transport_.openDevice();
    }

    bool DiagClient::openChannel()
    {
        transmissionFilterOk_ = false;
        engineFilter_ = transmissionFilter_ = transport::kNoFilter;

        if (!transport_.openChannel(transport::ChannelConfig{}))
            return false;

        engineFilter_ = transport_.addReplyFilter(obd2::kEngineRequest, obd2::kEngineReply);
        if (engineFilter_ == transport::kNoFilter)
            return false;

        transmissionFilter_ = transport_.addReplyFilter(obd2::kTransmissionRequest, obd2::kTransmissionReply);
        transmissionFilterOk_ = (transmissionFilter_ != transport::kNoFilter);
        return true;
    }

    void DiagClient::closeChannel()
    {
        if (!transport_.isChannelOpen())
            return;

        transport_.removeFilter(engineFilter_);
        if (transmissionFilterOk_)
            transport_.removeFilter(transmissionFilter_);
        transport_.closeChannel();
        transmissionFilterOk_ = false;
    }

    void DiagClient::close()
    {
        closeChannel();
        transport_.closeDevice();
    }

    // --- recovery ------------------------------------------------------------------------

    // Asks the engine ECU for its supported-PID list; true if it answers.
    bool DiagClient::probe()
    {
        std::vector<int> data;
        return queryPid(0x00, 800, data) == Result::Ok;
    }

    bool DiagClient::recover()
    {
        notify("  Resetting the cable's CAN channel...");

        closeChannel();
        if (openChannel() && probe()) {
            notify("  Recovered after a channel reset.");
            return true;
        }

        notify("  Still silent. Re-opening the whole device...");
        transport_.closeDevice();

        if (!transport_.openDevice()) {
            notify("  Could not re-open the adapter (status " + std::to_string(transport_.lastStatus()) +
                " " + transport_.lastError() + ").\n  Unplug and replug it, then restart the program.");
            return false;
        }

        if (openChannel() && probe()) {
            notify("  Recovered after a full device reset.");
            return true;
        }

        notify("  Still no reply. If the ignition is on, unplug and replug the cable.");
        return false;
    }

    // --- requests ------------------------------------------------------------------------

    int DiagClient::drainRx()
    {
        int total = 0;
        for (int i = 0; i < 40; ++i) {
            std::vector<transport::Message> frames;
            if (!transport_.receive(frames, 50, 0) || frames.empty())
                break;
            total += static_cast<int>(frames.size());
        }
        return total;
    }

    Result DiagClient::request(uint32_t requestId, uint32_t replyId, const common::Bytes& payload,
        int timeoutMs, common::Bytes& reply)
    {
        drainRx();

        transport::Message message;
        message.id = requestId;
        message.payload = payload;
        if (!transport_.send(message))
            return Result::Error;

        auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
        while (Clock::now() < deadline) {
            std::vector<transport::Message> frames;
            if (!transport_.receive(frames, kReceiveBatch, kReceiveWaitMs))
                return Result::Error;

            for (const transport::Message& frame : frames) {
                // An empty payload is our own echo or an indication, not an answer.
                if (frame.payload.empty() || frame.id != replyId)
                    continue;

                // 7F <sid> 78: the module is still working; keep waiting.
                if (frame.payload[0] == uds::kNegativeResponse && frame.payload.size() >= 3 &&
                    frame.payload[2] == uds::kNrcResponsePending) {
                    deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
                    continue;
                }

                reply = frame.payload;
                return Result::Ok;
            }
        }
        return Result::NoReply;
    }

    Result DiagClient::requestWithRecovery(uint32_t requestId, uint32_t replyId,
        const common::Bytes& payload, int timeoutMs, common::Bytes& reply)
    {
        Result result = request(requestId, replyId, payload, timeoutMs, reply);
        if (result == Result::NoReply) {
            notify("  no reply; trying a cable reset...");
            if (recover())
                result = request(requestId, replyId, payload, timeoutMs, reply);
        }
        return result;
    }

    Result DiagClient::queryPid(uint8_t pid, int timeoutMs, std::vector<int>& data)
    {
        drainRx();

        transport::Message message;
        message.id = obd2::kFunctionalRequest;
        message.payload = { obd2::kShowCurrentData, pid };
        if (!transport_.send(message))
            return Result::Error;

        const auto deadline = Clock::now() + std::chrono::milliseconds(timeoutMs);
        while (Clock::now() < deadline) {
            std::vector<transport::Message> frames;
            if (!transport_.receive(frames, kReceiveBatch, kReceiveWaitMs))
                return Result::Error;

            for (const transport::Message& frame : frames) {
                // 41 <pid> <data...>; anything shorter is our own echo or an indication.
                if (frame.payload.size() < 3)
                    continue;

                // Only the engine ECU: with the transmission's filter open, 0x7E9 replies
                // must not be mistaken for the engine's.
                if (frame.id == obd2::kEngineReply &&
                    frame.payload[0] == obd2::kShowCurrentData + uds::kPositiveResponseOffset &&
                    frame.payload[1] == pid) {
                    data.assign(frame.payload.begin() + 2, frame.payload.end());
                    return Result::Ok;
                }
            }
        }
        return Result::NoReply;
    }

    Result DiagClient::readDid(uint32_t requestId, uint32_t replyId, unsigned did, int timeoutMs,
        std::vector<int>& data)
    {
        const uint8_t hi = static_cast<uint8_t>(did >> 8);
        const uint8_t lo = static_cast<uint8_t>(did & 0xFF);

        common::Bytes reply;
        const Result result = request(requestId, replyId, { uds::kReadDataByIdentifier, hi, lo }, timeoutMs, reply);
        if (result != Result::Ok)
            return result;

        // Positive reply: 62 <id hi> <id lo> <data...>. Anything else is not our value.
        if (reply.size() < 4 || reply[0] != uds::kReadDataByIdentifier + uds::kPositiveResponseOffset ||
            reply[1] != hi || reply[2] != lo)
            return Result::NoReply;

        data.assign(reply.begin() + 3, reply.end());
        return Result::Ok;
    }

    // --- scoped filter ---------------------------------------------------------------------

    DiagClient::ScopedPair::ScopedPair(DiagClient& client, uint32_t requestId, uint32_t replyId)
        : client_(client)
    {
        if (isBuiltInPair(requestId, replyId)) {
            ok_ = true;
            return;
        }
        filter_ = client_.transport_.addReplyFilter(requestId, replyId);
        ok_ = (filter_ != transport::kNoFilter);
    }

    DiagClient::ScopedPair::~ScopedPair()
    {
        if (filter_ != transport::kNoFilter)
            client_.transport_.removeFilter(filter_);
    }
}
