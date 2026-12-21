#!/usr/bin/env python3
"""Test usbmuxd-bridge.exe against a fake usbmuxd.

Start the bridge with USBMUXD_SOCKET_ADDRESS=UNIX:<socket> first, then run:
    test-bridge.py <socket>

For each of 3 connections through 127.0.0.1:27015 it checks a ListDevices
round trip, then 1 MiB echoed back through both pump directions.
"""

import os
import socket
import struct
import sys
import threading
import time

DEVICE_LIST = (b'<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict><key>DeviceList</key><array>'
               b'<dict><key>DeviceID</key><integer>1</integer><key>Properties</key><dict>'
               b'<key>SerialNumber</key><string>FAKE-DEVICE</string></dict></dict></array></dict></plist>\n')
REQUEST = (b'<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict>'
           b'<key>MessageType</key><string>ListDevices</string></dict></plist>\n')


def recv_exact(sock, n):
    data = b""
    while len(data) < n:
        chunk = sock.recv(n - len(data))
        if not chunk:
            raise ConnectionError(f"EOF after {len(data)} of {n} bytes")
        data += chunk
    return data


def serve_client(conn):
    with conn:
        try:
            header = recv_exact(conn, 16)
        except ConnectionError:
            return  # readiness probe that connected and closed
        length, version, message, tag = struct.unpack("<IIII", header)
        recv_exact(conn, length - 16)
        conn.sendall(struct.pack("<IIII", 16 + len(DEVICE_LIST), version, message, tag) + DEVICE_LIST)
        while chunk := conn.recv(65536):
            conn.sendall(chunk)


def fake_usbmuxd(path):
    if os.path.exists(path):
        os.unlink(path)
    server = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    server.bind(path)
    server.listen()
    while True:
        conn, _ = server.accept()
        threading.Thread(target=serve_client, args=(conn,), daemon=True).start()


def client_round(n):
    payload = os.urandom(1 << 20)
    with socket.create_connection(("127.0.0.1", 27015), timeout=20) as sock:
        sock.sendall(struct.pack("<IIII", 16 + len(REQUEST), 1, 8, n) + REQUEST)
        length, version, message, tag = struct.unpack("<IIII", recv_exact(sock, 16))
        body = recv_exact(sock, length - 16)
        ok_reply = tag == n and b"FAKE-DEVICE" in body

        sender = threading.Thread(target=lambda: (sock.sendall(payload), sock.shutdown(socket.SHUT_WR)))
        sender.start()
        echoed = recv_exact(sock, len(payload))
        sender.join()
        ok_echo = echoed == payload
    print(f"connection {n}: ListDevices reply {'ok' if ok_reply else 'BAD'}, 1 MiB echo {'ok' if ok_echo else 'BAD'}")
    return ok_reply and ok_echo


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    threading.Thread(target=fake_usbmuxd, args=(sys.argv[1],), daemon=True).start()

    deadline = time.time() + 60
    while True:
        try:
            socket.create_connection(("127.0.0.1", 27015), timeout=1).close()
            break
        except OSError:
            if time.time() > deadline:
                sys.exit("bridge is not listening on 127.0.0.1:27015")
            time.sleep(0.5)

    results = [client_round(n) for n in range(1, 4)]
    sys.exit(0 if all(results) else 1)


if __name__ == "__main__":
    main()
