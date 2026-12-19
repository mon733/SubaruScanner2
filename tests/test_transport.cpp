#include "test_framework.h"

#include "fake_transport.h"

using testing::FakeTransport;
using transport::Message;

static FakeTransport::SimModule echoModule(uint32_t req, uint32_t reply)
{
    FakeTransport::SimModule m;
    m.request = req;
    m.reply = reply;
    m.handler = [](const common::Bytes& r) -> FakeTransport::Replies {
        if (r.size() == 2 && r[0] == 0x3E) return { { 0x7E, 0x00 } };
        return {};
    };
    return m;
}

int main()
{
    // The fake behaves like the adapter the code was written against.
    FakeTransport t;
    t.addModule(echoModule(0x7E1, 0x7E9));

    CHECK(!t.openChannel({}));                    // channel before device fails
    CHECK(t.openDevice());
    CHECK(t.openChannel({}));
    CHECK(t.isChannelOpen());

    std::vector<Message> rx;

    // no filter yet: the reply is dropped, only the echo/indication arrives
    CHECK(t.send(Message{ 0x7E1, { 0x3E, 0x00 } }));
    CHECK(t.receive(rx, 10, 0));
    CHECK_EQ(rx.size(), size_t(1));
    CHECK(rx[0].payload.empty());

    // with a filter the reply arrives after the echo
    const transport::FilterId f = t.addReplyFilter(0x7E1, 0x7E9);
    CHECK(f != transport::kNoFilter);
    CHECK(t.send(Message{ 0x7E1, { 0x3E, 0x00 } }));
    CHECK(t.receive(rx, 10, 0));
    CHECK_EQ(rx.size(), size_t(2));
    CHECK(rx[0].payload.empty());
    CHECK_EQ(rx[1].id, uint32_t(0x7E9));
    CHECK_EQ(common::toHex(rx[1].payload), std::string("7E 00"));

    // a stuck adapter accepts writes but never answers; reopening the channel frees it
    t.stuck = FakeTransport::Stuck::UntilChannelReopen;
    CHECK(t.send(Message{ 0x7E1, { 0x3E, 0x00 } }));
    CHECK(t.receive(rx, 10, 0));
    CHECK_EQ(rx.size(), size_t(1));
    t.closeChannel();
    CHECK(t.openChannel({}));
    CHECK(t.stuck == FakeTransport::Stuck::None);

    // closing the channel drops filters
    CHECK(t.send(Message{ 0x7E1, { 0x3E, 0x00 } }));
    CHECK(t.receive(rx, 10, 0));
    CHECK_EQ(rx.size(), size_t(1));

    return TEST_RESULT();
}
