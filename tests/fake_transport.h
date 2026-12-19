#pragma once

// An in-memory CAN adapter with scripted modules, for testing everything above the transport
// interface without hardware. It mimics the parts of a J2534 adapter that the code relies on:
//   * a reply only reaches the caller if a filter for its CAN ID exists on the open channel;
//   * every send is followed by an empty-payload echo/indication message;
//   * a "stuck" adapter accepts writes but never delivers replies (the clone's failure mode).

#include "transport/transport.h"

#include <algorithm>
#include <chrono>
#include <deque>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include <vector>

namespace testing
{
    class FakeTransport final : public transport::ITransport
    {
    public:
        using Replies = std::vector<common::Bytes>;
        using Handler = std::function<Replies(const common::Bytes& request)>;

        struct SimModule
        {
            uint32_t request = 0;
            uint32_t reply = 0;
            Handler handler;                 // returns the reply payloads for one request
            bool answersFunctional = false;  // also answers requests sent to 0x7DF
        };

        enum class Stuck { None, UntilChannelReopen, UntilDeviceReopen, Forever };

        // --- test controls ---
        std::vector<std::string> log;        // every call, in order
        std::vector<common::Bytes> sentPayloads;
        std::vector<uint32_t> sentIds;
        Stuck stuck = Stuck::None;
        bool deviceOpenFails = false;
        bool channelOpenFails = false;
        bool filtersFail = false;
        bool sendFails = false;

        void addModule(SimModule module) { modules_.push_back(std::move(module)); }

        // --- ITransport ---
        bool openDevice() override
        {
            log.push_back("openDevice");
            if (deviceOpenFails) { fail(7, "device open failed"); return false; }
            deviceOpen_ = true;
            if (stuck == Stuck::UntilDeviceReopen || stuck == Stuck::UntilChannelReopen)
                stuck = Stuck::None;
            return true;
        }

        void closeDevice() override
        {
            log.push_back("closeDevice");
            channelOpen_ = false;
            filters_.clear();
            deviceOpen_ = false;
        }

        std::string firmwareVersion() const override { return "fake 1.0"; }

        bool openChannel(const transport::ChannelConfig&) override
        {
            log.push_back("openChannel");
            if (!deviceOpen_ || channelOpen_ || channelOpenFails) { fail(8, "channel open failed"); return false; }
            channelOpen_ = true;
            if (stuck == Stuck::UntilChannelReopen)
                stuck = Stuck::None;
            return true;
        }

        void closeChannel() override
        {
            log.push_back("closeChannel");
            channelOpen_ = false;
            filters_.clear();
        }

        bool isChannelOpen() const override { return channelOpen_; }

        transport::FilterId addReplyFilter(uint32_t requestId, uint32_t replyId) override
        {
            log.push_back("addFilter " + hex(requestId) + " " + hex(replyId));
            if (!channelOpen_ || filtersFail) { fail(9, "filter failed"); return transport::kNoFilter; }
            const transport::FilterId id = nextFilter_++;
            filters_[id] = replyId;
            return id;
        }

        void removeFilter(transport::FilterId id) override
        {
            log.push_back("removeFilter");
            filters_.erase(id);
        }

        bool send(const transport::Message& message) override
        {
            if (!channelOpen_ || sendFails) { fail(10, "send failed"); return false; }

            sentIds.push_back(message.id);
            sentPayloads.push_back(message.payload);
            queue_.push_back(transport::Message{ message.id, {} });     // transmit echo

            if (stuck != Stuck::None)
                return true;                                            // accepted, never answered

            for (const SimModule& module : modules_) {
                const bool addressed = (message.id == module.request) ||
                                       (message.id == 0x7DF && module.answersFunctional);
                if (!addressed || !module.handler)
                    continue;
                for (const common::Bytes& payload : module.handler(message.payload))
                    if (hasFilterFor(module.reply))
                        queue_.push_back(transport::Message{ module.reply, payload });
            }
            return true;
        }

        bool receive(std::vector<transport::Message>& out, size_t maxMessages, int timeoutMs) override
        {
            out.clear();
            if (!channelOpen_) { fail(11, "receive failed"); return false; }

            if (queue_.empty() && timeoutMs > 0)
                std::this_thread::sleep_for(std::chrono::milliseconds(timeoutMs));

            while (!queue_.empty() && out.size() < maxMessages) {
                out.push_back(std::move(queue_.front()));
                queue_.pop_front();
            }
            return true;
        }

        long lastStatus() const override { return status_; }
        std::string lastError() const override { return error_; }

        int count(const std::string& entry) const
        {
            return static_cast<int>(std::count(log.begin(), log.end(), entry));
        }

    private:
        static std::string hex(uint32_t v)
        {
            static const char* digits = "0123456789ABCDEF";
            std::string s;
            do { s.insert(s.begin(), digits[v & 0xF]); v >>= 4; } while (v != 0);
            return s;
        }

        bool hasFilterFor(uint32_t replyId) const
        {
            for (const auto& entry : filters_)
                if (entry.second == replyId)
                    return true;
            return false;
        }

        void fail(long status, const std::string& error) { status_ = status; error_ = error; }

        std::vector<SimModule> modules_;
        std::map<transport::FilterId, uint32_t> filters_;
        std::deque<transport::Message> queue_;
        transport::FilterId nextFilter_ = 1;
        bool deviceOpen_ = false;
        bool channelOpen_ = false;
        long status_ = 0;
        std::string error_;
    };
}
