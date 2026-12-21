/*
 * usbmuxd-bridge: forwards 127.0.0.1:27015 (where iTunes looks for Apple Mobile
 * Device Service) to the host usbmuxd Unix socket.
 *
 * Runs inside Wine as the "Apple Mobile Device Service" Windows service.
 * Needs AF_UNIX socket support in Wine (wine-staging ws2_32-af_unix).
 * "--console" runs it in the foreground for testing.
 */

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <afunix.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define SERVICE_NAME L"Apple Mobile Device Service"
#define LISTEN_PORT 27015

static const char *socket_paths[] = { "Z:\\run\\usbmuxd", "Z:\\var\\run\\usbmuxd" };

static SERVICE_STATUS_HANDLE status_handle;
static SERVICE_STATUS status;
static SOCKET listener = INVALID_SOCKET;
static volatile LONG stopping;

struct pump
{
    SOCKET from, to;
};

static void log_msg(const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    fprintf(stderr, "usbmuxd-bridge: ");
    vfprintf(stderr, fmt, args);
    fprintf(stderr, "\n");
    fflush(stderr);
    va_end(args);
}

static SOCKET connect_usbmuxd(void)
{
    const char *env = getenv("USBMUXD_SOCKET_ADDRESS");
    char custom[UNIX_PATH_MAX];
    const char *paths[ARRAYSIZE(socket_paths)];
    unsigned int attempt, count = 0, i;
    SOCKADDR_UN addr;
    SOCKET s;
    char *p;

    /* Same override libusbmuxd understands, e.g. "UNIX:/run/usbmuxd". */
    if (env && !strncmp(env, "UNIX:", 5) && strlen(env + 5) + 3 <= sizeof(custom))
    {
        snprintf(custom, sizeof(custom), "Z:%s", env + 5);
        for (p = custom; *p; p++) if (*p == '/') *p = '\\';
        paths[count++] = custom;
    }
    else
    {
        for (i = 0; i < ARRAYSIZE(socket_paths); i++) paths[count++] = socket_paths[i];
    }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;

    /* usbmuxd exits when its last device goes away and only comes back on the
     * next hotplug, so the socket can be missing for a while. */
    for (attempt = 0; attempt < 50 && !stopping; attempt++)
    {
        for (i = 0; i < count; i++)
        {
            if ((s = socket(AF_UNIX, SOCK_STREAM, 0)) == INVALID_SOCKET)
            {
                log_msg("socket(AF_UNIX) failed: %d (Wine without AF_UNIX support?)", WSAGetLastError());
                return INVALID_SOCKET;
            }
            strcpy(addr.sun_path, paths[i]);
            if (!connect(s, (SOCKADDR *)&addr, sizeof(addr))) return s;
            closesocket(s);
        }
        Sleep(100);
    }
    log_msg("could not connect to usbmuxd, is it running?");
    return INVALID_SOCKET;
}

static DWORD WINAPI pump_thread(void *arg)
{
    struct pump *pump = arg;
    char buffer[65536];
    int len, sent, ret;

    while ((len = recv(pump->from, buffer, sizeof(buffer), 0)) > 0)
    {
        for (sent = 0; sent < len; sent += ret)
            if ((ret = send(pump->to, buffer + sent, len - sent, 0)) <= 0) goto done;
    }
done:
    shutdown(pump->to, SD_SEND);
    shutdown(pump->from, SD_RECEIVE);
    return 0;
}

static DWORD WINAPI client_thread(void *arg)
{
    SOCKET client = (SOCKET)(ULONG_PTR)arg, usbmuxd;
    struct pump up, down;
    HANDLE threads[2];

    if ((usbmuxd = connect_usbmuxd()) == INVALID_SOCKET)
    {
        closesocket(client);
        return 0;
    }

    up.from = client;
    up.to = usbmuxd;
    down.from = usbmuxd;
    down.to = client;
    threads[0] = CreateThread(NULL, 0, pump_thread, &up, 0, NULL);
    threads[1] = CreateThread(NULL, 0, pump_thread, &down, 0, NULL);
    if (threads[0] && threads[1])
        WaitForMultipleObjects(2, threads, TRUE, INFINITE);
    else
        log_msg("CreateThread failed: %lu", GetLastError());
    if (threads[0]) CloseHandle(threads[0]);
    if (threads[1]) CloseHandle(threads[1]);
    closesocket(usbmuxd);
    closesocket(client);
    return 0;
}

static BOOL start_listener(void)
{
    struct sockaddr_in addr = { 0 };
    unsigned int attempt;

    addr.sin_family = AF_INET;
    addr.sin_port = htons(LISTEN_PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    for (attempt = 0; attempt < 20; attempt++)
    {
        if ((listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) == INVALID_SOCKET) break;
        if (!bind(listener, (struct sockaddr *)&addr, sizeof(addr)) && !listen(listener, SOMAXCONN))
            return TRUE;
        log_msg("bind/listen on 127.0.0.1:%d failed: %d, retrying", LISTEN_PORT, WSAGetLastError());
        closesocket(listener);
        listener = INVALID_SOCKET;
        Sleep(500);
    }
    return FALSE;
}

static void accept_loop(void)
{
    SOCKET client;
    HANDLE thread;

    log_msg("listening on 127.0.0.1:%d", LISTEN_PORT);
    while (!stopping)
    {
        if ((client = accept(listener, NULL, NULL)) == INVALID_SOCKET)
        {
            if (!stopping) log_msg("accept failed: %d", WSAGetLastError());
            break;
        }
        if ((thread = CreateThread(NULL, 0, client_thread, (void *)(ULONG_PTR)client, 0, NULL)))
            CloseHandle(thread);
        else
            closesocket(client);
    }
}

static void set_status(DWORD state, DWORD exit_code)
{
    status.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    status.dwCurrentState = state;
    status.dwControlsAccepted = state == SERVICE_RUNNING ? SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN : 0;
    status.dwWin32ExitCode = exit_code;
    status.dwWaitHint = state == SERVICE_RUNNING || state == SERVICE_STOPPED ? 0 : 5000;
    SetServiceStatus(status_handle, &status);
}

static DWORD WINAPI control_handler(DWORD control, DWORD type, void *data, void *context)
{
    switch (control)
    {
    case SERVICE_CONTROL_STOP:
    case SERVICE_CONTROL_SHUTDOWN:
        set_status(SERVICE_STOP_PENDING, NO_ERROR);
        InterlockedExchange(&stopping, 1);
        closesocket(listener);
        return NO_ERROR;
    case SERVICE_CONTROL_INTERROGATE:
        return NO_ERROR;
    default:
        return ERROR_CALL_NOT_IMPLEMENTED;
    }
}

static void WINAPI service_main(DWORD argc, WCHAR **argv)
{
    WSADATA data;

    if (!(status_handle = RegisterServiceCtrlHandlerExW(SERVICE_NAME, control_handler, NULL)))
        return;
    set_status(SERVICE_START_PENDING, NO_ERROR);

    if (WSAStartup(MAKEWORD(2, 2), &data) || !start_listener())
    {
        set_status(SERVICE_STOPPED, ERROR_SERVICE_SPECIFIC_ERROR);
        return;
    }
    set_status(SERVICE_RUNNING, NO_ERROR);
    accept_loop();
    WSACleanup();
    set_status(SERVICE_STOPPED, NO_ERROR);
}

int main(int argc, char **argv)
{
    SERVICE_TABLE_ENTRYW table[] =
    {
        { (WCHAR *)SERVICE_NAME, service_main },
        { NULL, NULL },
    };
    WSADATA data;

    if (argc > 1 && !strcmp(argv[1], "--console"))
    {
        if (WSAStartup(MAKEWORD(2, 2), &data) || !start_listener()) return 1;
        accept_loop();
        WSACleanup();
        return 0;
    }

    if (!StartServiceCtrlDispatcherW(table))
    {
        log_msg("not started by the service manager (%lu); use --console to run in the foreground", GetLastError());
        return 1;
    }
    return 0;
}
