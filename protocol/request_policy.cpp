#include "protocol/request_policy.h"

#include "protocol/obd2.h"
#include "protocol/uds.h"

namespace protocol
{
    bool ReadOnlyPolicy::allows(const transport::Message& message, uint8_t& service) const
    {
        service = 0;
        if (message.payload.empty())
            return false;

        const common::Bytes& p = message.payload;
        const size_t len = p.size();
        service = p[0];

        if (message.id < obd2::kFirstDiagnosticId || message.id > obd2::kLastDiagnosticId)
            return false;

        switch (p[0])
        {
        case obd2::kShowCurrentData:
        case obd2::kReadStoredCodes:
        case obd2::kVehicleInformation:
            return true;
        case uds::kReadDataByIdentifier:                // 22 <id hi> <id lo> [more identifiers]
            return len >= 3 && ((len - 1) % 2) == 0;
        case uds::kReadDtcInformation:
            return len >= 2;
        case uds::kTesterPresent:                       // 3E 00 or 3E 80
            return len == 2 && (p[1] == 0x00 || p[1] == 0x80);
        case uds::kDiagnosticSessionControl:            // default session only
            return len == 2 && p[1] == 0x01;
        default:
            return false;
        }
    }
}
