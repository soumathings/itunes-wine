/* Probe: can a Windows program under Wine talk to the host usbmuxd over AF_UNIX? */
#include <winsock2.h>
#include <afunix.h>
#include <stdio.h>
#include <string.h>

static const char plist[] =
    "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
    "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
    "<plist version=\"1.0\"><dict>"
    "<key>MessageType</key><string>ListDevices</string>"
    "<key>ClientVersionString</key><string>afunix-probe</string>"
    "<key>ProgName</key><string>afunix-probe</string>"
    "</dict></plist>\n";

static int recv_all(SOCKET s, char *buf, int len)
{
    int got = 0, ret;
    while (got < len)
    {
        if ((ret = recv(s, buf + got, len - got, 0)) <= 0) return ret;
        got += ret;
    }
    return got;
}

static void probe(const char *path)
{
    SOCKADDR_UN addr = { AF_UNIX };
    unsigned int header[4];
    char reply[65536];
    int len, ret;
    SOCKET s;

    printf("== %s\n", path);
    if ((s = socket(AF_UNIX, SOCK_STREAM, 0)) == INVALID_SOCKET)
    {
        printf("socket(AF_UNIX) failed: %d\n", WSAGetLastError());
        return;
    }
    strcpy(addr.sun_path, path);
    if (connect(s, (SOCKADDR *)&addr, sizeof(addr)))
    {
        printf("connect failed: %d\n", WSAGetLastError());
        closesocket(s);
        return;
    }
    printf("connect ok\n");

    header[0] = sizeof(header) + (unsigned int)strlen(plist); /* total length */
    header[1] = 1; /* version: plist */
    header[2] = 8; /* message: plist */
    header[3] = 1; /* tag */
    if (send(s, (char *)header, sizeof(header), 0) != sizeof(header) ||
        send(s, plist, (int)strlen(plist), 0) != (int)strlen(plist))
    {
        printf("send failed: %d\n", WSAGetLastError());
        closesocket(s);
        return;
    }

    if ((ret = recv_all(s, (char *)header, sizeof(header))) != sizeof(header))
    {
        printf("recv header failed: ret %d, error %d\n", ret, WSAGetLastError());
        closesocket(s);
        return;
    }
    len = (int)header[0] - (int)sizeof(header);
    printf("reply: length %u version %u message %u tag %u\n", header[0], header[1], header[2], header[3]);
    if (len <= 0 || len >= (int)sizeof(reply) || recv_all(s, reply, len) != len)
    {
        printf("recv payload failed: error %d\n", WSAGetLastError());
        closesocket(s);
        return;
    }
    reply[len] = 0;
    printf("payload:\n%s\n", reply);
    {
        const char *p = reply;
        int devices = 0;
        while ((p = strstr(p, "<key>SerialNumber</key>"))) { devices++; p++; }
        printf("devices in reply: %d\n", devices);
    }
    if ((len = (int)strlen(reply)) > 0)
    {
        const char *serial = strstr(reply, "<key>SerialNumber</key>");
        if (serial) printf("first serial entry: %.80s\n", serial);
    }
    closesocket(s);
}

int main(int argc, char **argv)
{
    WSADATA data;
    int i;

    if (WSAStartup(MAKEWORD(2, 2), &data))
    {
        printf("WSAStartup failed\n");
        return 1;
    }
    if (argc > 1)
        for (i = 1; i < argc; i++) probe(argv[i]);
    else
    {
        probe("Z:\\run\\usbmuxd");
        probe("Z:\\var\\run\\usbmuxd");
    }
    WSACleanup();
    return 0;
}
