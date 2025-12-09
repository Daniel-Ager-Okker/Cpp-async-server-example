FROM registry.red-soft.ru/ubi8/ubi:latest AS binary-builder

USER 0

RUN dnf update -y && \
    dnf install -y libstdc++-static gcc-c++ make cmake rpm-build rpmdevtools systemd-devel lsof procps

WORKDIR /usr/src/app

COPY . .

# Build binary
RUN rm -rf build && \
    cmake -S . -B build && \
    cmake --build build --parallel 8



FROM registry.red-soft.ru/ubi8/ubi:latest AS rpm-builder

USER 0

RUN dnf update -y && \
    dnf install -y libstdc++-static gcc-c++ make cmake rpm-build rpmdevtools systemd-devel lsof

WORKDIR /cpp-server-1.0.0

COPY --from=binary-builder /usr/src/app/ .
RUN rm -rf build
COPY --from=binary-builder /usr/src/app/build/src/cpp-server ./pkg-rpm/

# Build rpm
RUN rpmdev-setuptree && \
    cp pkg-rpm/cpp-server.spec ~/rpmbuild/SPECS/ && \
    tar -czf /root/rpmbuild/SOURCES/cpp-server-1.0.0.tar.gz /cpp-server-1.0.0

WORKDIR /root/rpmbuild/

RUN rpmbuild -bb SPECS/cpp-server.spec
