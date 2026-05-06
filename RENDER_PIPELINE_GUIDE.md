# RenderPipeline 阅读导图

这份导图不是在重复代码注释，而是告诉你 **面试讲解** 和 **代码复习** 时，应该按什么顺序理解 [src/RenderPipeline.cpp](src/RenderPipeline.cpp)。

## 一句话先讲清楚

`RenderPipeline` 做的事情是：

1. 先把带动画和变换的场景画进离屏纹理
2. 再把这张纹理经过若干个后处理 pass
3. 最后把最后一张结果纹理画回窗口

也就是：

```text
scene pass -> ping-pong post-process passes -> screen pass
```

---

## 面试讲解顺序

如果你要向面试官讲这个文件，按下面顺序最稳。

### 1. 先讲类职责

看 [include/RenderPipeline.h](include/RenderPipeline.h)：

- `handleInput(...)`
  - CPU 侧更新参数和 pass 开关
- `renderFrame(...)`
  - 每帧的高层入口

这一步先说明：

> `main.cpp` 不再直接堆 OpenGL 细节，真正的渲染阶段管理在 `RenderPipeline` 里。

---

### 2. 再讲资源所有权

看 `RenderPipeline` 的成员：

- `Shader`
  - scene shader
  - screen shader
  - grayscale / brightness / color shift / blur shaders
- `Texture`
  - 原始输入纹理
- `Framebuffer`
  - `sceneFramebuffer_`
  - `pingPongFramebuffer_`
- fullscreen quad geometry

这一步要讲清：

> 这个类拥有完整的“输入纹理 -> 中间纹理 -> 最终上屏”的资源链。

---

### 3. 再讲每帧入口 `renderFrame(...)`

看 [src/RenderPipeline.cpp](src/RenderPipeline.cpp) 里的 `renderFrame(...)`。

这是整份代码最值得先读的函数，因为它把每帧流程压成了三步：

1. `updateWindowTitle(...)`
2. `renderScenePass(...)`
3. `runPostProcessPipeline(...)`
4. `renderScreenPass(...)`

面试时最好的讲法是：

> 每一帧我先更新 CPU 侧状态展示，然后做场景 pass，把结果写进离屏纹理；接着跑多 pass 后处理；最后再把最终结果画回默认 framebuffer。

---

## 代码阅读顺序

### 第一步：`renderScenePass(...)`

这一步回答：

> 原始画面是怎么来的？

重点看：

- 绑定 `sceneFramebuffer_`
- 设置 `uTime / uResolution / uParameters / uModel`
- 绑定原始输入纹理
- draw full-screen quad

这里要建立的脑图是：

```text
source texture + scene shader + uniforms
-> scene framebuffer color texture
```

---

### 第二步：`runPostProcessPipeline(...)`

这一步回答：

> 为什么需要 Day 8 的 ping-pong？

这里最关键的是：

- `currentInputTextureId`
- `currentOutputFramebuffer`
- 每做完一个 pass，就把输出 texture 变成下一个 pass 的输入
- 两张 FBO 交替，避免同一张 texture 同时读写

这里要讲清楚的点是：

> multi-pass 的关键不是“画很多次”，而是“上一次输出成为下一次输入”。

---

### 第三步：单个 post-process pass 函数

依次看：

- `renderStrengthPostProcessPass(...)`
- `renderTexelStrengthPostProcessPass(...)`
- `renderBlurPostProcessPass(...)`

这几个函数的意义是：

- 它们都做同一件事：  
  **读一张输入纹理，跑一个 shader，把结果写到某个输出 framebuffer**

差别只在于：

- 有的只需要 `uStrength`
- 有的还需要 `uTexelSize`
- blur 还需要 `uKernelRadius`

面试时你可以把它们概括成：

> 这是几个不同参数形状的后处理 pass 模板。

---

### 第四步：`renderScreenPass(...)`

这一步回答：

> 最终结果怎么回到屏幕？

这里会：

- `Framebuffer::bindDefault()`
- 绑定最后一张中间纹理
- 用最简单的 screen shader 再画一次 quad

这一步的核心解释是：

> 最终显示不是直接来自 scene pass，而是来自最后一个 post-process 输出纹理。

---

## 面试时最值得强调的 5 个点

### 1. CPU 和 GPU 的边界

- CPU：
  - 选 pass
  - 绑定 FBO / texture / shader
  - 更新 uniforms
- GPU：
  - 跑 vertex/fragment shaders
  - 生成每个 pass 的输出纹理

### 2. 为什么需要 FBO

因为后处理需要先得到一张中间图像，再把它作为下一步输入。

### 3. 为什么需要 ping-pong

因为不能安全地从同一张 texture 读，同时又往同一张 texture 写。

### 4. 为什么 full-screen quad 足够

因为这些效果本质上是在对整张图像的每个像素做处理。

### 5. 为什么 pass 数量会影响性能

因为每增加一个 pass，就多一次：

- framebuffer 绑定
- full-screen draw
- 全屏 fragment shader 执行

blur 还会增加更多 texture samples。

---

## 建议复习方式

如果你下次只想花 10 分钟复习：

1. 先看 `renderFrame(...)`
2. 再看 `renderScenePass(...)`
3. 再看 `runPostProcessPipeline(...)`
4. 最后快速扫一遍四个 post-process shaders

如果你能把这四步顺着讲出来，这个项目对面试就已经够用了。
