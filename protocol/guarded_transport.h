#pragma once

#include "protocol/request_policy.h"
#include "transport/transport.h"

#include <string>

namespace protocol
{
    // Wraps any transport and refuses to send what the policy does not allow. Everything else is
    // passed straight through. After a refused send, lastStatus()/lastError() describe the
    // refusal until the next call.
    class GuardedTransport final : public transport::ITransport
    {
    public:
        GuardedTransport(transport::ITransport& inner, const IRequestPolicy& policy);

        bool openDevice() override;
        void closeDevice() override;
        std::string firmwareVersion() const override;

        bool openChannel(const transport::ChannelConfig& config) override;
        void closeChannel() override;
        bool isChannelOpen() const override;

        transport::FilterId addReplyFilter(uint32_t requestId, uint32_t replyId) override;
        void removeFilter(transport::FilterId id) override;

        bool send(const transport::Message& message) override;
        bool receive(std::vector<transport::Message>& out, size_t maxMessages, int timeoutMs) override;

        long lastStatus() const override;
        std::string lastError() const override;

    private:
        transport::ITransport& inner_;
        const IRequestPolicy& policy_;
        bool blocked_ = false;
        std::string blockedError_;
    };
}
