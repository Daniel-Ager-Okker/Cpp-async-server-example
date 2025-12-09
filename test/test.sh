#!/usr/bin/bash

function is_executable() {
    local fpath="$1"

    if [[ -x "$fpath" ]]; then
        return 0
    else
        return 1
    fi
}

function test_idle_server_run() {
    echo "====== test_idle_server_run ======"

    $SERVER_PATH &

    for port in "${PORTS[@]}"; do
        pid=$(lsof -i :$port | grep "cpp-s" | awk '{print $2}') ||
        {
            echo "Error: no one pid uses port $port\n"
            exit -1
        }
        echo "Pid uses port $port is $pid"

        if [[ -d "/proc/$PID" ]]; then
            exe_path=$(readlink -f "/proc/$pid/exe")

            if [ "$SERVER_PATH" != "$exe_path" ]; then
                echo "Etalon exe path is $SERVER_PATH"
                echo "Pid $pid was borned by $exe_path"
                echo "Error: pid $pid was borned by another program"
            exit -1
            fi

        else
            echo "Error: can't get info about pid $pid"
            exit -1
        fi
    done

    kill -15 $pid
    sleep 3

    echo -e "========================================\n"
}

function test_udp() {
    echo "====== test_udp ======"

    # 1.Run server
    $SERVER_PATH &
    pid=$!
    sleep 1

    # 2.Send some message from TCP-client (TODO: analyze output)
    "$UDP_CLIENT_PATH" "127.0.0.1" "3182" "GET any_command HTTP/0.9"
    sleep 1
    echo ""

    "$UDP_CLIENT_PATH" "127.0.0.1" "3182" "GET /any_cmd_with_slash HTTP/0.9"
    sleep 1
    echo ""

    "$UDP_CLIENT_PATH" "127.0.0.1" "3182" "GET /time HTTP/0.9"
    sleep 1
    echo ""

    "$UDP_CLIENT_PATH" "127.0.0.1" "3182" "GET /stats HTTP/0.9"
    sleep 1
    echo ""

    "$UDP_CLIENT_PATH" "127.0.0.1" "3182" "GET /shutdown HTTP/0.9"
    echo ""

    if ps --pid $pid > /dev/null; then
        echo "Error: server was not stopped after shutdown command"
        exit -1
    fi

    echo -e "========================================\n"
}

function test_tcp() {
    echo "====== test_tcp ======"

    # 1.Run server
    $SERVER_PATH > /dev/null 2>&1 &
    pid=$!
    sleep 1

    # 2.Send some message from TCP-client (TODO: analyze output)
    $TCP_CLIENT_PATH "127.0.0.1" "3181" "GET any_command HTTP/0.9"
    sleep 1
    echo ""

    $TCP_CLIENT_PATH "127.0.0.1" "3181" "GET /any_cmd_with_slash HTTP/0.9"
    sleep 1
    echo ""

    $TCP_CLIENT_PATH "127.0.0.1" "3181" "GET /time HTTP/0.9"
    sleep 1
    echo ""

    $TCP_CLIENT_PATH "127.0.0.1" "3181" "GET /stats HTTP/0.9"
    sleep 1
    echo ""

    $TCP_CLIENT_PATH "127.0.0.1" "3181" "GET /shutdown HTTP/0.9"
    sleep 3
    echo ""

    if ps --pid $pid > /dev/null; then
        echo "Error: server was not stopped after shutdown command"
        exit -1
    fi

    echo -e "========================================\n"
}


PORTS=(3181 3182)

SERVER_PATH=$1
if is_executable $SERVER_PATH; then
    echo "Path to server is $SERVER_PATH"
else
    echo "$SERVER_PATH is not executable!"
    exit -1
fi

TCP_CLIENT_PATH=$2
if is_executable $TCP_CLIENT_PATH; then
    echo "Path to test TCP client is $TCP_CLIENT_PATH"
else
    echo "$TCP_CLIENT_PATH is not executable!"
    exit -1
fi

UDP_CLIENT_PATH=$3
if is_executable $UDP_CLIENT_PATH; then
    echo "Path to test UDP client is $UDP_CLIENT_PATH"
else
    echo "$UDP_CLIENT_PATH is not executable!"
    exit -1
fi


test_idle_server_run
test_udp
test_tcp