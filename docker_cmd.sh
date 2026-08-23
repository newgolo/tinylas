#!/bin/bash
THIS_PATH=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
###########################################################
# 设置容器参数
if [ $# -gt 1 ];then
    PROJECT_NAME=$2
else
    PROJECT_NAME=tinylas
fi

CONTAINER=build-$PROJECT_NAME
DOCKERIMG=ubuntu18-amd64:latest
USER_HOME="/home/${USER_NAME}"
USER_ARGS="--privileged --user ${USER_NAME}"
if [ -z "$USER_NAME"  -o "${USER_NAME}" = "root" ]; then
    USER_HOME="/root"
    USER_ARGS=""
fi
###########################################################
if [ "$1" == "build" ];then
    # echo "not support subcommand \"build\"!"
    # exit 1
    docker pull ${DOCKERIMG}
    docker stop $CONTAINER
    docker rm $CONTAINER
    docker run -it $USER_ARGS --name $CONTAINER --entrypoint="$USER_HOME/$PROJECT_NAME/xbuild/build.sh" -v $THIS_PATH:$USER_HOME/$PROJECT_NAME $DOCKERIMG bash 
elif [ "$1" == "xbuild" ]; then
    docker pull ${DOCKERIMG}
    docker stop $CONTAINER
    docker rm $CONTAINER
    docker run -it $USER_ARGS --name $CONTAINER --entrypoint="$USER_HOME/$PROJECT_NAME/xbuild/build.sh" -v $THIS_PATH:$USER_HOME/$PROJECT_NAME $DOCKERIMG bash 
elif [ "$1" == "create" ]; then
    docker run -it $USER_ARGS --name $CONTAINER --network=host --entrypoint="" -v $THIS_PATH:$USER_HOME/$PROJECT_NAME $DOCKERIMG bash 
elif [ "$1" == "start" ]; then
    docker start $CONTAINER         # 启动容器
    docker attach $CONTAINER        # 进入容器
elif [ "$1" == "run" ]; then        # 执行一个已经开启的容器
    docker start $CONTAINER
    docker exec -it $CONTAINER bash
else
    echo "$0 [build | xbuild | create | start | run] <project_name>"
fi
