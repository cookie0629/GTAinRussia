#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <wincrypt.h>
#include <vector>
#include <string>
#include <mutex>
#include <deque>
#include <thread>
#include "Host.h"

namespace LocalHost
{
static HANDLE OutputRead{}, InputWrite{};
static PROCESS_INFORMATION Server{};
static std::thread Reader;
static std::mutex Mutex;
static std::deque<std::string> Pending;
static HWAVEIN Microphone{};
static WAVEHDR Buffer{};
static char Audio[960000]{};
static void ReadReplies()
{
    char chunk[8192];
    DWORD count = 0;
    std::string carry;
    while (ReadFile(OutputRead, chunk, sizeof(chunk), &count, nullptr) && count)
    {
        carry.append(chunk, count);
        std::size_t end;
        while ((end = carry.find('\n')) != std::string::npos)
        {
            std::lock_guard<std::mutex> guard(Mutex);
            Pending.push_back(carry.substr(0, end));
            carry.erase(0, end + 1);
        }
    }
    std::lock_guard<std::mutex> guard(Mutex);
    Pending.push_back(R"({"type":"error","error":"本地服务已退出，请重新启动游戏。"})");
}
bool Open()
{
    wchar_t location[4096] = {};
    GetModuleFileNameW(nullptr, location, 4096);
    std::wstring root(location);
    root.resize(root.find_last_of(L"\\"));
    SetCurrentDirectoryW(root.c_str());
    {
        std::lock_guard<std::mutex> guard(Mutex);
        Pending.clear();
    }
    SECURITY_ATTRIBUTES sa{sizeof(sa), nullptr, TRUE};
    HANDLE outWrite{}, inRead{};
    if (!CreatePipe(&OutputRead, &outWrite, &sa, 0) || !CreatePipe(&inRead, &InputWrite, &sa, 0))
        return false;
    SetHandleInformation(OutputRead, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(InputWrite, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = inRead;
    si.hStdOutput = outWrite;
    si.hStdError = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    wchar_t command[] = L"node.exe --disable-warning=ExperimentalWarning server/bridge.ts";
    const bool ok = CreateProcessW((root + L"\\node.exe").c_str(), command, nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                                   nullptr, root.c_str(), &si, &Server);
    CloseHandle(si.hStdError);
    CloseHandle(outWrite);
    CloseHandle(inRead);
    if (ok)
        Reader = std::thread(ReadReplies);
    return ok;
}
void Send(const std::string &data)
{
    DWORD count = 0;
    std::string line = data + "\n";
    WriteFile(InputWrite, line.c_str(), static_cast<DWORD>(line.size()), &count, nullptr);
}
bool Poll(std::string &data)
{
    std::lock_guard<std::mutex> guard(Mutex);
    if (Pending.empty())
        return false;
    data = std::move(Pending.front());
    Pending.pop_front();
    return true;
}
bool BeginSpeech()
{
    WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 1, 16000, 32000, 2, 16, 0};
    if (Microphone || waveInOpen(&Microphone, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR)
        return false;
    Buffer = {};
    Buffer.lpData = Audio;
    Buffer.dwBufferLength = sizeof(Audio);
    if (waveInPrepareHeader(Microphone, &Buffer, sizeof(Buffer)) == 0 &&
        waveInAddBuffer(Microphone, &Buffer, sizeof(Buffer)) == 0 && waveInStart(Microphone) == 0)
        return true;
    Speech();
    return false;
}
std::string Speech()
{
    if (!Microphone)
        return {};
    waveInStop(Microphone);
    waveInReset(Microphone);
    waveInUnprepareHeader(Microphone, &Buffer, sizeof(Buffer));
    waveInClose(Microphone);
    Microphone = nullptr;
    if (Buffer.dwBytesRecorded < 3200)
        return {};
    DWORD n = 0;
    const DWORD flags = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
    auto *bytes = reinterpret_cast<const BYTE *>(Audio);
    CryptBinaryToStringA(bytes, Buffer.dwBytesRecorded, flags, nullptr, &n);
    std::string out(n, '\0');
    CryptBinaryToStringA(bytes, Buffer.dwBytesRecorded, flags, &out[0], &n);
    out.resize(n);
    return out;
}
std::string Clipboard()
{
    if (!OpenClipboard(nullptr))
        return {};
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    std::string result;
    if (h)
    {
        const auto *value = static_cast<const wchar_t *>(GlobalLock(h));
        if (value)
        {
            int size = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
            if (size > 1 && size < 3000)
            {
                result.resize(size);
                WideCharToMultiByte(CP_UTF8, 0, value, -1, &result[0], size, nullptr, nullptr);
                result.pop_back();
            }
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return result;
}
void Close()
{
    if (Microphone)
        Speech();
    if (!Server.hProcess)
        return;
    CloseHandle(InputWrite);
    if (WaitForSingleObject(Server.hProcess, 3500) == WAIT_TIMEOUT)
        TerminateProcess(Server.hProcess, 1);
    Reader.join();
    CloseHandle(OutputRead);
    CloseHandle(Server.hProcess);
    CloseHandle(Server.hThread);
    Server = {};
}
} // namespace LocalHost
