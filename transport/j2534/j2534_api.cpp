#include "transport/j2534/j2534_api.h"

#include <cstring>

namespace J2534
{
    namespace
    {
        // J2534 function pointers

        using OpenFn = long(__stdcall*)(void*, ULONG32J*);
        using CloseFn = long(__stdcall*)(ULONG32J);

        using ConnectFn = long(__stdcall*)(
            ULONG32J, ULONG32J, ULONG32J,
            ULONG32J, ULONG32J*
            );

        using DisconnectFn = long(__stdcall*)(ULONG32J);

        using WriteFn = long(__stdcall*)(
            ULONG32J, PASSTHRU_MSG*,
            ULONG32J*, ULONG32J
            );

        using ReadFn = long(__stdcall*)(
            ULONG32J, PASSTHRU_MSG*,
            ULONG32J*, ULONG32J
            );

        using StartFilterFn = long(__stdcall*)(
            ULONG32J, ULONG32J,
            PASSTHRU_MSG*, PASSTHRU_MSG*,
            PASSTHRU_MSG*, ULONG32J*
            );

        using StopFilterFn = long(__stdcall*)(
            ULONG32J, ULONG32J
            );

        using ReadVersionFn = long(__stdcall*)(
            ULONG32J, char*, char*, char*
            );

        using LastErrorFn = long(__stdcall*)(char*);

        HMODULE dll = nullptr;

        ULONG32J deviceID = 0;
        ULONG32J channelID = 0;

        bool initialized = false;
        bool connected = false;

        long lastStatus = 0;

        std::string firmware;
        std::string dllVersion;
        std::string apiVersion;
        std::string lastError;

        OpenFn pOpen = nullptr;
        CloseFn pClose = nullptr;
        ConnectFn pConnect = nullptr;
        DisconnectFn pDisconnect = nullptr;
        WriteFn pWrite = nullptr;
        ReadFn pRead = nullptr;
        StartFilterFn pStartFilter = nullptr;
        StopFilterFn pStopFilter = nullptr;
        ReadVersionFn pReadVersion = nullptr;
        LastErrorFn pLastError = nullptr;

        std::string FindDLL()
        {
            HKEY root;

            LONG rc = RegOpenKeyExA(
                HKEY_LOCAL_MACHINE,
                "SOFTWARE\\PassThruSupport.04.04",
                0,
                KEY_READ | KEY_WOW64_32KEY,
                &root
            );

            if (rc != ERROR_SUCCESS)
                return "";

            std::string result;

            for (DWORD i = 0; ; ++i)
            {
                char subkey[256] = {};
                DWORD length = sizeof(subkey);

                if (RegEnumKeyExA(
                    root, i, subkey, &length,
                    nullptr, nullptr, nullptr, nullptr
                ) != ERROR_SUCCESS)
                    break;

                HKEY key;

                if (RegOpenKeyExA(
                    root, subkey, 0,
                    KEY_READ | KEY_WOW64_32KEY,
                    &key
                ) != ERROR_SUCCESS)
                    continue;

                char name[256] = {};
                char path[1024] = {};

                DWORD size = sizeof(name);
                DWORD type = 0;

                RegQueryValueExA(
                    key, "Name", nullptr, &type,
                    reinterpret_cast<LPBYTE>(name), &size
                );

                size = sizeof(path);
                type = 0;

                RegQueryValueExA(
                    key, "FunctionLibrary", nullptr, &type,
                    reinterpret_cast<LPBYTE>(path), &size
                );

                RegCloseKey(key);

                std::string description = name;
                description += subkey;

                if (result.empty() &&
                    description.find("OpenPort") != std::string::npos &&
                    path[0] != '\0')
                {
                    result = path;
                }

                if (result.empty() &&
                    description.find("Tactrix") != std::string::npos &&
                    path[0] != '\0')
                {
                    result = path;
                }
            }

            RegCloseKey(root);
            return result;
        }

        template<typename T>
        bool LoadFunction(T& function, const char* name)
        {
            // Via void* so the FARPROC-to-function-pointer cast is explicit and warning free.
            function = reinterpret_cast<T>(
                reinterpret_cast<void*>(GetProcAddress(dll, name))
                );

            return function != nullptr;
        }

        bool Check(long rc)
        {
            lastStatus = rc;
            lastError.clear();

            if (rc == STATUS_NOERROR)
                return true;

            if (pLastError)
            {
                char buffer[256] = {};

                if (pLastError(buffer) == STATUS_NOERROR)
                    lastError = buffer;
            }

            return false;
        }

        void ReadVersionInfo()
        {
            if (!pReadVersion)
                return;

            char fw[128] = {};
            char dv[128] = {};
            char av[128] = {};

            if (pReadVersion(deviceID, fw, dv, av)
                == STATUS_NOERROR)
            {
                firmware = fw;
                dllVersion = dv;
                apiVersion = av;
            }
        }
    }

    bool Initialize()
    {
        if (initialized)
            return true;

        std::string path = FindDLL();

        if (path.empty())
            return false;

        dll = LoadLibraryA(path.c_str());

        if (!dll)
            return false;

        bool success = true;

        success &= LoadFunction(pOpen, "PassThruOpen");
        success &= LoadFunction(pClose, "PassThruClose");
        success &= LoadFunction(pConnect, "PassThruConnect");
        success &= LoadFunction(pDisconnect, "PassThruDisconnect");
        success &= LoadFunction(pWrite, "PassThruWriteMsgs");
        success &= LoadFunction(pRead, "PassThruReadMsgs");
        success &= LoadFunction(pStartFilter, "PassThruStartMsgFilter");
        success &= LoadFunction(pStopFilter, "PassThruStopMsgFilter");
        success &= LoadFunction(pLastError, "PassThruGetLastError");

        // Optional function
        LoadFunction(pReadVersion, "PassThruReadVersion");

        if (!success)
        {
            FreeLibrary(dll);
            dll = nullptr;
            return false;
        }

        if (!Check(pOpen(nullptr, &deviceID)))
        {
            FreeLibrary(dll);
            dll = nullptr;
            return false;
        }

        initialized = true;

        ReadVersionInfo();

        return true;
    }

    void Shutdown()
    {
        if (connected)
            Disconnect();

        if (initialized && pClose)
            pClose(deviceID);

        if (dll)
            FreeLibrary(dll);

        dll = nullptr;
        deviceID = 0;
        channelID = 0;

        initialized = false;
        connected = false;
    }

    bool IsConnected()
    {
        return connected;
    }

    bool Connect(ULONG32J protocol, ULONG32J baudRate)
    {
        if (!initialized || connected)
            return false;

        if (!Check(pConnect(
            deviceID,
            protocol,
            0,
            baudRate,
            &channelID
        )))
            return false;

        connected = true;
        return true;
    }

    void Disconnect()
    {
        if (!connected)
            return;

        Check(pDisconnect(channelID));

        connected = false;
        channelID = 0;
    }

    bool WriteMessage(const PASSTHRU_MSG& msg)
    {
        if (!connected)
            return false;

        PASSTHRU_MSG copy = msg;
        ULONG32J count = 1;

        long rc = pWrite(
            channelID,
            &copy,
            &count,
            1000
        );

        if (!Check(rc))
            return false;

        return count == 1;
    }

    bool ReadMessages(
        std::vector<PASSTHRU_MSG>& messages,
        ULONG32J maxMessages,
        ULONG32J timeout
    )
    {
        messages.clear();

        if (!connected || maxMessages == 0)
            return false;

        messages.resize(maxMessages);

        ULONG32J count = maxMessages;

        long rc = pRead(
            channelID,
            messages.data(),
            &count,
            timeout
        );

        // J2534 reports how many messages it actually read in 'count',
        // even when it returns a timeout, so keep whatever arrived.
        // A timeout or empty buffer is normal when polling CAN.
        if (rc == STATUS_NOERROR ||
            rc == ERR_TIMEOUT ||
            rc == ERR_BUFFER_EMPTY)
        {
            if (count > maxMessages)
                count = maxMessages;

            messages.resize(count);
            lastStatus = rc;
            lastError.clear();
            return true;
        }

        messages.clear();
        Check(rc);
        return false;
    }

    bool StartPassFilter(ULONG32J& filterID, ULONG32J responseId, ULONG32J requestId)
    {
        if (!connected)
            return false;

        PASSTHRU_MSG mask = {}, pattern = {}, flowControl = {};

        mask.ProtocolID = pattern.ProtocolID = flowControl.ProtocolID = ISO15765;

        // ISO15765_FRAME_PAD, so flow control frames are padded like requests
        mask.TxFlags = pattern.TxFlags = flowControl.TxFlags = 0x40;

        mask.DataSize = 4;
        memset(mask.Data, 0xFF, 4);

        auto putId = [](unsigned char* d, ULONG32J id) {
            d[0] = (id >> 24) & 0xFF;
            d[1] = (id >> 16) & 0xFF;
            d[2] = (id >> 8) & 0xFF;
            d[3] = id & 0xFF;
        };

        // Match ECU responses from responseId
        pattern.DataSize = 4;
        putId(pattern.Data, responseId);

        // Send flow control using requestId
        flowControl.DataSize = 4;
        putId(flowControl.Data, requestId);

        return Check(pStartFilter(
            channelID,
            FLOW_CONTROL_FILTER,
            &mask,
            &pattern,
            &flowControl,
            &filterID
        ));
    }

    void StopFilter(ULONG32J filterID)
    {
        if (connected)
            Check(pStopFilter(channelID, filterID));
    }

    std::string GetFirmwareVersion()
    {
        return firmware;
    }

    std::string GetDllVersion()
    {
        return dllVersion;
    }

    std::string GetApiVersion()
    {
        return apiVersion;
    }

    long GetLastStatus()
    {
        return lastStatus;
    }

    std::string GetLastError()
    {
        return lastError;
    }
}
