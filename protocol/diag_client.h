#pragma once

#include "common/bytes.h"
#include "transport/transport.h"

#include <functional>
#include <string>
#include <vector>

namespace protocol
{
    enum class Result
    {
        Ok,         // a frame from the module arrived (a refusal counts: check reply[0] == 0x7F)
        NoReply,    // nothing arrived in time
        Error       // the transport failed (see lastError)
    };

    // Request/reply diagnostics over any transport::ITransport, plus the cable-recovery logic.
    // Behaviour (timeouts, filters, recovery order) matches the original single-file program.
    class DiagClient
    {
    public:
        using Notifier = std::function<void(const std::string&)>;

        explicit DiagClient(transport::ITransport& transport);

        // Progress text during recover(); the UI decides how to show it.
        void setNotifier(Notifier notifier) { notifier_ = std::move(notifier); }

        // --- connection ---
        bool openDevice();
        bool openChannel();         // channel + the engine and transmission reply filters
        void closeChannel();
        void close();               // channel and device

        // Resets the cable from software: first the CAN channel, then the whole device.
        // Returns true once the engine ECU answers again.
        bool recover();

        // False if the transmission's reply filter could not be created at openChannel().
        bool transmissionFilterOk() const { return transmissionFilterOk_; }

        // --- requests ---
        // Physical request to requestId; waits for a frame from replyId. A "response pending"
        // refusal (0x78) restarts the wait.
        Result request(uint32_t requestId, uint32_t replyId, const common::Bytes& payload,
            int timeoutMs, common::Bytes& reply);

        // Same, but if nothing answers it runs recover() once and retries.
        Result requestWithRecovery(uint32_t requestId, uint32_t replyId, const common::Bytes& payload,
            int timeoutMs, common::Bytes& reply);

        // OBD-II mode 01 PID from the engine ECU (functional request, reply from 0x7E8).
        // `data` receives the bytes after "41 <pid>".
        Result queryPid(uint8_t pid, int timeoutMs, std::vector<int>& data);

        // Service 0x22 read of one identifier; `data` receives the bytes after "62 <id>".
        // A refusal counts as NoReply.
        Result readDid(uint32_t requestId, uint32_t replyId, unsigned did, int timeoutMs,
            std::vector<int>& data);

        // Throws away frames still waiting in the adapter; returns how many.
        int drainRx();

        long lastStatus() const { return transport_.lastStatus(); }
        std::string lastError() const { return transport_.lastError(); }
        std::string firmwareVersion() const { return transport_.firmwareVersion(); }

        // A reply filter for one request/reply pair that is removed again when it goes out of
        // scope, unless the pair already has a permanent filter (engine, transmission).
        class ScopedPair
        {
        public:
            ScopedPair(DiagClient& client, uint32_t requestId, uint32_t replyId);
            ~ScopedPair();
            ScopedPair(const ScopedPair&) = delete;
            ScopedPair& operator=(const ScopedPair&) = delete;

            bool ok() const { return ok_; }

        private:
            DiagClient& client_;
            transport::FilterId filter_ = transport::kNoFilter;
            bool ok_ = false;
        };

    private:
        void notify(const std::string& text) const;
        bool probe();

        transport::ITransport& transport_;
        Notifier notifier_;
        transport::FilterId engineFilter_ = transport::kNoFilter;
        transport::FilterId transmissionFilter_ = transport::kNoFilter;
        bool transmissionFilterOk_ = false;
    };
}
