# YOLOv5 TensorRT ROS 2 Node

This package provides a ROS 2 interface for YOLOv5 object detection using TensorRT optimization.

## 🔗 Core Optimization
The core inference logic and optimization pipeline are based on my previous work:
👉 **[Original Optimization Project](https://github.com/azsxfv92/Urban_Perception)**

## Features
- ~ 62.5 FPS Performance (0.47ms latency per frame)
- Asynchronous Multi-threading (Pre-process, Inference, Post-process)
- Zero-copy pipeline design