#!/bin/bash
THIS_PATH=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
CLANG_FORMAT="/usr/bin/clang-format-15"
#############################################
# Usage: clang_format <source_dir> <...>
# <source_dir> 源码所在目录
#############################################
# 指定要格式化的代码根目录
if [ $# -ne 0 ];then
    SRC_DIRS=($@)
else
    SRC_DIRS=(sources/tinylas sources/appkit)
fi

# 指定格式化风格
if [ -f "$THIS_PATH/.clang-format" ];then
    STYLE="-style=file"
else
    STYLE="-style=Google"
fi

# 递归格式化所有源码文件
function format_source_recursed(){
    if [ $# -ne 1 ];then
        echo "$0 <source_dir>"
        return 1
    fi
    SRC_DIR=$1
    # 格式化*.h/*.c/*.cpp文件
    find $SRC_DIR -name '*.h' -o -name '*.c' -o -name '*.cpp' | while read -r FILE
    do
        echo "format file [$STYLE]: $FILE"
        ${CLANG_FORMAT} $STYLE -i "$FILE"
    done
    return 0
}

# 遍历源码目录数组
for DIR in "${SRC_DIRS[@]}"
    do
        if [ -d $DIR ];then
            format_source_recursed $DIR
        else
            echo "directory($DIR) not exist!"
        fi
    done

echo "format all source finished."