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
        httpd_proc = sp.Popen([EXECUTABLE] if args == [] else [EXECUTABLE] +
        args, stdout=f, stderr=sp.PIPE, bufsize=0)
    time.sleep(0.2)
    return httpd_proc

def kill_httpd(proc):
    # or proc.send_signals(sp.SIGINT)
    proc.kill()

def test_bad_config_bad_arg():
    proc = spawn_httpd("out.log", ["--pid_file", "/tmp/HTTPd.pid", "--ip", HOST,
        "--port", PORT, "--root_dir", "./test root dir/",
        "--server_name", "httpd", "--non", "c_fou_de_faire_ca"])
    proc.wait(1)
    try:
        assert proc.returncode == 2
    finally:
        kill_httpd(proc)

def test_bad_config_no_pid():
    proc = spawn_httpd("out.log", ["--ip", HOST,
        "--port", PORT, "--root_dir", "./test root dir/",
        "--server_name", "httpd"])
    proc.wait(1)
    try:
        assert proc.returncode == 2
    finally:
        kill_httpd(proc)

def test_bad_config_no_server_name():
    proc = spawn_httpd("out.log", ["--pid_file", "/tmp/HTTPd.pid", "--ip", HOST,
        "--port", PORT, "--root_dir", "./test root dir/"])
    proc.wait(1)
    try:
        assert proc.returncode == 2
    finally:
        kill_httpd(proc)

def test_bad_config_no_port():
    proc = spawn_httpd("out.log", ["--pid_file", "/tmp/HTTPd.pid", "--ip", HOST, "--root_dir", "./test root dir/",
        "--server_name", "httpd"])
    proc.wait(1)
    try:
        assert proc.returncode == 2
    finally:
        kill_httpd(proc)

def test_bad_config_no_ip():
    proc = spawn_httpd("out.log", ["--pid_file", "/tmp/HTTPd.pid",
        "--port", PORT, "--root_dir", "./test root dir/",
        "--server_name", "httpd"])
    proc.wait(1)
    try:
        assert proc.returncode == 2
    finally:
        kill_httpd(proc)

def test_bad_config_no_root_dir():
    proc = spawn_httpd("out.log", ["--pid_file", "/tmp/HTTPd.pid", "--ip", HOST,
        "--port", PORT, "--server_name", "httpd"])
    proc.wait(1)
    try:
        assert proc.returncode == 2
    finally:
        kill_httpd(proc)
