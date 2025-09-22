#!/bin/bash

# 进入3rd目录
cd `pwd`/3rd || exit 1

# 遍历所有子目录并压缩
for dir in */; do
  # 移除末尾的斜杠
  dir_name=${dir%/}
  
  # 跳过非目录文件
  if [[ ! -d "$dir_name" ]]; then
    continue
  fi
  
  # 创建tar.gz压缩包
  echo "正在压缩 $dir_name ..."
  tar -czf "${dir_name}.tar.gz" "$dir_name"
  
  # 检查压缩是否成功
  if [[ $? -eq 0 ]]; then
    echo "$dir_name 已成功压缩为 ${dir_name}.tar.gz"
  else
    echo "错误：$dir_name 压缩失败"
  fi
done

echo "所有目录压缩完成！"
