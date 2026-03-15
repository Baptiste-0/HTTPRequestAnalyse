import subprocess as sp
import http
import requests
import socket
import pytest
import time

HOST = "127.0.0.1"
PORT = "8080"
EXECUTABLE = "./httpd"

def spawn_httpd(stdout_filename, args= []):
    with open(stdout_filename) as f:
        httpd_proc = sp.Popen([EXECUTABLE, "--pid_file", "/tmp/HTTPd.pid", "--ip", HOST,
        "--port", PORT, "--root_dir", "tests/file_test",
        "--server_name", "httpd"] if args == [] else [EXECUTABLE] +
        args, stdout=f, stderr=sp.PIPE, bufsize=0)
    time.sleep(0.2)
    return httpd_proc

def kill_httpd(proc):
    # or proc.send_signals(sp.SIGINT)
    proc.kill()

def test_ask_content_index():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"GET /index.html HTTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "<html><body><h1>index.html</h1></body></html>" in resp_decoded
    finally:
        kill_httpd(proc)

def test_ask_content_index_no_url():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"GET / HTTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "<html><body><h1>index.html</h1></body></html>" in resp_decoded
    finally:
        kill_httpd(proc)

def test_ask_content_index():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"HEAD /index.html HTTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "200" in resp_decoded
    finally:
        kill_httpd(proc)

def test_ask_content_index():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"HEAD / HTTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "200" in resp_decoded
    finally:
        kill_httpd(proc)
