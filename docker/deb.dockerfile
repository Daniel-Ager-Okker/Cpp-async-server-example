FROM ubuntu:latest

USER 0

RUN apt update && apt install -y cmake build-essential lsof

WORKDIR /usr/src/app

COPY . .

# Build binary
RUN rm -rf build && \
    cmake -S . -B build && \
    cmake --build build --parallel 8

# Build deb
RUN cp build/src/cpp-server pkg-deb/usr/sbin/ && \
    dpkg-deb --build pkg-deb cpp-server_1.0.0_amd64.deb