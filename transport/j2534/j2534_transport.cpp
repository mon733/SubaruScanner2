#include "transport/j2534/j2534_transport.h"

#include "transport/j2534/j2534_api.h"

namespace transport
{
    namespace
    {
        constexpr J2534::ULONG32J kFramePad = 0x40;     // ISO15765_FRAME_PAD
        constexpr size_t kMaxPayload = sizeof(J2534::PASSTHRU_MSG::Data) - 4;
    }

    bool J2534Transport::openDevice()
    {
        return J2534::Initialize();
    }

    void J2534Transport::closeDevice()
    {
        J2534::Shutdown();
    }

    std::string J2534Transport::firmwareVersion() const
    {
        return J2534::GetFirmwareVersion();
    }

    bool J2534Transport::openChannel(const ChannelConfig& config)
    {
        return J2534::Connect(J2534::ISO15765, config.bitrate);
    }

    void J2534Transport::closeChannel()
    {
        J2534::Disconnect();
    }

    bool J2534Transport::isChannelOpen() const
    {
        return J2534::IsConnected();
    }

    FilterId J2534Transport::addReplyFilter(uint32_t requestId, uint32_t replyId)
    {
        J2534::ULONG32J native = 0;
        if (!J2534::StartPassFilter(native, replyId, requestId))
            return kNoFilter;
        return static_cast<FilterId>(native);
    }

    void J2534Transport::removeFilter(FilterId id)
    {
        if (id != kNoFilter)
            J2534::StopFilter(static_cast<J2534::ULONG32J>(id));
    }

    bool J2534Transport::send(const Message& message)
    {
        if (message.payload.size() > kMaxPayload)
            return false;

        J2534::PASSTHRU_MSG frame{};
        frame.ProtocolID = J2534::ISO15765;
        frame.TxFlags = kFramePad;
        frame.Data[0] = static_cast<unsigned char>((message.id >> 24) & 0xFF);
        frame.Data[1] = static_cast<unsigned char>((message.id >> 16) & 0xFF);
        frame.Data[2] = static_cast<unsigned char>((message.id >> 8) & 0xFF);
        frame.Data[3] = static_cast<unsigned char>(message.id & 0xFF);
        for (size_t i = 0; i < message.payload.size(); ++i)
            frame.Data[4 + i] = message.payload[i];
        frame.DataSize = 4 + static_cast<J2534::ULONG32J>(message.payload.size());

        return J2534::WriteMessage(frame);
    }

    bool J2534Transport::receive(std::vector<Message>& out, size_t maxMessages, int timeoutMs)
    {
        out.clear();

        std::vector<J2534::PASSTHRU_MSG> frames;
        if (!J2534::ReadMessages(frames,
                static_cast<J2534::ULONG32J>(maxMessages),
                static_cast<J2534::ULONG32J>(timeoutMs)))
            return false;

        for (const J2534::PASSTHRU_MSG& frame : frames)
        {
            if (frame.DataSize < 4)
                continue;

            Message message;
            message.id = (static_cast<uint32_t>(frame.Data[0]) << 24) |
                         (static_cast<uint32_t>(frame.Data[1]) << 16) |
                         (static_cast<uint32_t>(frame.Data[2]) << 8) |
                          static_cast<uint32_t>(frame.Data[3]);

            // Data size 4 = just the ID: a transmit echo or "start of message" indication.
            if (frame.DataSize > 4)
                message.payload.assign(frame.Data + 4, frame.Data + frame.DataSize);

            out.push_back(std::move(message));
        }
        return true;
    }

    long J2534Transport::lastStatus() const
    {
        return J2534::GetLastStatus();
    }

    std::string J2534Transport::lastError() const
    {
        return J2534::GetLastError();
    }
}
