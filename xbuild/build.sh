#!/bin/bash
THIS_PATH=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
cd $THIS_PATH
export XPROJECT_ROOT=$THIS_PATH/..
export XBUILD_PLATFORM=linux-amd64

if [ $# -lt 1 ]; then
    TARGET_NAME=tinylas
else
    TARGET_NAME=$1
fi

OUTPUT_PATH=$THIS_PATH/$XBUILD_PLATFORM
BUILD_PATH=$OUTPUT_PATH/build
INSTALL_PATH=$OUTPUT_PATH/install
mkdir -p $BUILD_PATH $INSTALL_PATH

cd $BUILD_PATH
cmake ../../..
if [ $? -ne 0 ]; then
    echo "project cmake configure error, exit!"
    exit 1
fi

make -j
if [ $? -ne 0 ]; then
    echo "project build error, exit!"
    exit 1
fi

make install
if [ $? -ne 0 ]; then
    echo "project install error, exit!"
    exit 1
fi
echo "project build success."

cd $OUTPUT_PATH
tar zcf $TARGET_NAME.tar.gz install
if [ $? -ne 0 ]; then
    echo "project pack error, exit!"
    exit 1
fi
echo "package($TARGET_NAME.tar.gz) success."
