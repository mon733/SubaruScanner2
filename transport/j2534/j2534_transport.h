#pragma once

#include "transport/transport.h"

namespace transport
{
    // ITransport on top of a J2534 PassThru DLL (ISO15765 channel). Windows only.
    class J2534Transport final : public ITransport
    {
    public:
        bool openDevice() override;
        void closeDevice() override;
        std::string firmwareVersion() const override;

        bool openChannel(const ChannelConfig& config) override;
        void closeChannel() override;
        bool isChannelOpen() const override;

        FilterId addReplyFilter(uint32_t requestId, uint32_t replyId) override;
        void removeFilter(FilterId id) override;

        bool send(const Message& message) override;
        bool receive(std::vector<Message>& out, size_t maxMessages, int timeoutMs) override;

        long lastStatus() const override;
        std::string lastError() const override;
    };
}
