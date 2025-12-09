#!/usr/bin/bash

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )"

rm -rf $SCRIPT_DIR/dist/*

# 1.Get rpm package
docker build --tag rpm_img_bin_build --file docker/rpm.dockerfile --target binary-builder . ||
{
    echo "Can't build rpm binary docker"
    exit -1
}

if docker ps --format "{{.Names}}" | grep -q "^rpm_container\$"; then
    docker stop rpm_container
fi
if docker ps -a --format "{{.Names}}" | grep -q "^rpm_container\$"; then
    docker rm rpm_container
fi
docker run --rm -d --name rpm_container rpm_img_bin_build tail -f /dev/null ||
{
    echo "Can't create rpm docker container"
    exit -1
}

docker exec -w /usr/src/app/build rpm_container ctest ||
{
    echo "Tests rpm docker container failed"
    exit -1
}


docker build --tag rpm_img_rpm_build --file docker/rpm.dockerfile --target rpm-builder . ||
{
    echo "Can't build rpm package docker"
    exit -1
}

if docker ps --format "{{.Names}}" | grep -q "^pkg_rpm_container\$"; then
    docker stop pkg_rpm_container
fi
if docker ps -a --format "{{.Names}}" | grep -q "^pkg_rpm_container\$"; then
    docker rm pkg_rpm_container
fi
docker run --rm -d --name pkg_rpm_container rpm_img_rpm_build tail -f /dev/null ||
{
    echo "Can't create rpm docker container"
    exit -1
}
docker cp pkg_rpm_container:/root/rpmbuild/RPMS/noarch/. ./dist/ ||

docker stop pkg_rpm_container
docker rm pkg_rpm_container
docker stop rpm_container
docker rm rpm_container
docker rmi rpm_img_bin_build
docker rmi rpm_img_rpm_build


# 2.Get deb package
docker build -t deb_img_build -f docker/deb.dockerfile . ||
{
    echo "Can't build deb package"
    exit -1
}

if docker ps --format "{{.Names}}" | grep -q "^deb_container\$"; then
    docker stop deb_container
fi
if docker ps -a --format "{{.Names}}" | grep -q "^deb_container\$"; then
    docker rm deb_container
fi
docker run --rm -d --name deb_container deb_img_build tail -f /dev/null ||
{
    echo "Can't create deb docker container"
    exit -1
}

docker exec -w /usr/src/app/build deb_container ctest ||
{
    echo "Tests deb docker container failed"
    exit -1
}

docker cp deb_container:/usr/src/app/cpp-server_1.0.0_amd64.deb ./dist
docker stop deb_container
docker rmi deb_img_build
