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
        "--port", PORT, "--root_dir", "./test root dir/",
        "--server_name", "httpd"] if args == [] else [EXECUTABLE] +
        args, stdout=f, stderr=sp.PIPE, bufsize=0)
    time.sleep(0.2)
    return httpd_proc

def kill_httpd(proc):
    # or proc.send_signals(sp.SIGINT)
    proc.kill()

def test_bad_request_HTTP():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"GET /index.html FTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "400" in resp_decoded
    finally:
        kill_httpd(proc)
    
def test_bad_request_host():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"HEAD /in\0dex.html FTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "400" in resp_decoded
    finally:
        kill_httpd(proc)
    
def test_bad_request_empty_line():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"GET /index.html FTP/1.1\r\nHost: {HOST}:{PORT}\r\nConnection: close\r\n\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "400" in resp_decoded
    finally:
        kill_httpd(proc)

def test_bad_request_line_too_many_spaces1():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"HEAD /index.html FTP/1.1\r\nHost:  {HOST}:{PORT}\r\nConnection: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "400" in resp_decoded
    finally:
        kill_httpd(proc)

def test_bad_request_line_too_many_spaces2():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"GET /index.html FTP/1.1\r\nHost: {HOST}:{PORT} \r\nConnection: close  \r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "400" in resp_decoded
    finally:
        kill_httpd(proc)

def test_bad_request_line_zero_name():
    proc = spawn_httpd("out.log")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, int(PORT)))
    request = f"GET /index.html FTP/1.1\r\nHost: {HOST}:{PORT} \r\nConne\0ction: close\r\n\r\n"
    sock.sendall(request.encode())
    resp = sock.recv(1024)
    resp_decoded = resp.decode()
    try:
        assert "400" in resp_decoded
    finally:
        kill_httpd(proc)
