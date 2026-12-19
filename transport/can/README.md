# transport/can

Reserved for transports that talk to the bus directly instead of through a J2534 driver:

* **SocketCAN** (Linux): implement `transport::ITransport` on top of `can-isotp` sockets, one per
  request/reply pair registered with `addReplyFilter`.
* **Custom USB/CAN adapter**: implement `ITransport` over the adapter's raw frames, adding ISO-TP
  segmentation and flow control here (a small `isotp` helper belongs in this directory).

The rest of the program only sees `transport/transport.h`, so adding one of these means writing
the class and selecting it in `app/main.cpp`. Nothing is implemented here yet.
