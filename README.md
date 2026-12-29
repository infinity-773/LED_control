# 目标跟踪

从电脑摄像头读取画面，实时检测并标注目标。支持绿色物体、运动区域和红色圆环三种检测策略，默认跟踪绿色物体。

## 目录结构

```text
.
├── src/                    # 可执行程序入口
├── include/vision/     # 库的公开头文件
├── lib/                    # 库实现
├── CMakeLists.txt
└── README.md
```

# 指定摄像头编号与检测策略
./build/project 1 motion
./build/project 0 color
./build/project 0 ring
```

`ring` 模式通过红色 HSV 阈值和轮廓层级筛选圆环，画面中有多个符合条件的圆环时标注面积最大的一个。


