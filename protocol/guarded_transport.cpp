#include "protocol/guarded_transport.h"

#include <cstdio>

namespace protocol
{
    GuardedTransport::GuardedTransport(transport::ITransport& inner, const IRequestPolicy& policy)
        : inner_(inner), policy_(policy)
    {
    }

    bool GuardedTransport::openDevice() { blocked_ = false; return inner_.openDevice(); }
    void GuardedTransport::closeDevice() { blocked_ = false; inner_.closeDevice(); }
    std::string GuardedTransport::firmwareVersion() const { return inner_.firmwareVersion(); }

    bool GuardedTransport::openChannel(const transport::ChannelConfig& config)
    {
        blocked_ = false;
        return inner_.openChannel(config);
    }

    void GuardedTransport::closeChannel() { blocked_ = false; inner_.closeChannel(); }
    bool GuardedTransport::isChannelOpen() const { return inner_.isChannelOpen(); }

    transport::FilterId GuardedTransport::addReplyFilter(uint32_t requestId, uint32_t replyId)
    {
        blocked_ = false;
        return inner_.addReplyFilter(requestId, replyId);
    }

    void GuardedTransport::removeFilter(transport::FilterId id)
    {
        blocked_ = false;
        inner_.removeFilter(id);
    }

    bool GuardedTransport::send(const transport::Message& message)
    {
        uint8_t service = 0;
        if (!policy_.allows(message, service))
        {
            char text[96];
            std::snprintf(text, sizeof(text), "BLOCKED by %s (service 0x%02X)",
                policy_.name(), static_cast<unsigned>(service));
            blocked_ = true;
            blockedError_ = text;
            return false;
        }

        blocked_ = false;
        return inner_.send(message);
    }

    bool GuardedTransport::receive(std::vector<transport::Message>& out, size_t maxMessages, int timeoutMs)
    {
        blocked_ = false;
        return inner_.receive(out, maxMessages, timeoutMs);
    }

    long GuardedTransport::lastStatus() const
    {
        return blocked_ ? -1 : inner_.lastStatus();
    }

    std::string GuardedTransport::lastError() const
    {
        return blocked_ ? blockedError_ : inner_.lastError();
    }
}
