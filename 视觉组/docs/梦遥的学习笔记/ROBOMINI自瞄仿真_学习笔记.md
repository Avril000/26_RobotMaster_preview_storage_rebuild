# ROBOMINI 自瞄仿真算法考核 · 学习笔记

> 整理自官方仿真包 `robomini_sim` 的 `ALGORITHM.md`（技术文档）。
> 这份笔记是**学习者视角**：每一节按「考什么 → 怎么做 → 为什么 → 坑」组织，
> 并和咱们之前本地做的 V1/V2/V3/V4 对照，帮你把两套东西串起来。
> 运行环境：Ubuntu 22.04 宿主机 + Docker（ROS 2 Jazzy + Gazebo Harmonic），蓝方 side=blue。

---

## 0. 先建立全局观：四道题其实是一条流水线

别把四道题当成四个独立作业——它们是一条链上的四个环节，评委想看的是你能把它们**串成闭环**。

```
Gazebo 仿真世界（机关灯效 / 云台 / 相机 / 命中判定）
        │  ros_gz_bridge
        ▼
/camera/image_raw ──► ①灯效识别 ──► 标注画面（②显示/录制）
/rune/state       ──► ③位姿解算 ──► yaw / pitch
枪口坐标 + 实测角 ──►  ③所需转角
        ▼  20 Hz 闭环（④）
/vision_to_gimbal ──► launcher ──► 云台转动 / 发射 ──► 命中 ──► 换靶 ──► 回到开头
```

| 题 | 考点 | 分值 | 一句话 |
|---|---|---|---|
| 1 | 灯效识别与标注 | 10 | 从相机图里看出哪个靶待激活 |
| 2 | 相机实时显示 | 10 | 把画面接出来、实时显示/录下来 |
| 3 | 位姿解算 + 枪管转角 | 10 | 算出瞄准角，再减去当前角得到「要转多少」 |
| 4 | 部署仿真闭环击打 | 40 | 把前三题接进 20 Hz 控制环，四阶段打靶 |

**记牢这条主线**：① 看画面 → ② 显示 → ③ 算角度 → ④ 转过去打。**四道题 = 一个自瞄机器人**。

---

## 1. 系统总览：谁是谁（双实现）

| 组件 | 角色 | 对应 |
|---|---|---|
| `gz_plugins` | Gazebo 插件：机关旋转 / 灯效 / 命中判定 / 云台 | 仿真世界的"物理规则" |
| `robomini_sim`（平台侧） | 裁判状态机 / 云台封装 / launch | 出题方给的环境 |
| `robomini_aim`（算法侧·Python） | 四题全实现 | **你要写的东西** |
| `robomini_aim_cpp`（算法侧·C++） | 与上等价的 C++ 版 | 同一套算法的另一种语言 |

**为什么要双实现**：Python 版是算法原型（改起来快、好调试），C++ 版是工程落地（rclcpp + cv_bridge）。两者功能等价，而且 `geometry.hpp` / `light_detector.hpp` **不依赖 ROS**，可以单独拿出来跑单测——这个"算法与平台解耦"的思想，跟咱们本地版把 `energy_detect.hpp` 抽出来给 V1/V2/V4 复用是**同一个套路**。

**自瞄节点只依赖算法侧可见的 4 个接口**：相机话题、`/rune/state`、`/gimbal_to_vision`、`/launcher/<side>/state`。裁判的 `/rune/hit`、`/score` 只用来画面提示和结果核对——**别偷看裁判答案去做识别**，这既是规则也是诚实。

---

## 2. 环境搭建：为什么非得用 Docker

### 考点
把 ROS 2 Jazzy + Gazebo Harmonic 跑起来，并验证插件、话题、包都在。

### 为什么这么折腾
- 官方支持平台是 **Ubuntu 24.04**（Jazzy +.gz-sim8 只在这上面）；
- 本机是 **22.04**，官方源只有 Humble/Fortress，`gz-sim8` 的 API 不兼容；
- 结论：**全部仿真放进 `ros:jazzy-ros-base` 容器**，项目目录挂到 `/sim`。

### 四个脚本各干嘛
```
scripts/docker.sh image   # 构建镜像 robomini_sim:jazzy-gzharmonic
scripts/docker.sh build   # 容器内编译 gz 插件 + colcon 工作区
scripts/docker.sh sim     # 无头启动，render_backend:=cpu（llvmpipe 软渲染）
scripts/verify.sh         # 校验 gz 版本 / 插件 .so / colcon 包 / 关键话题
```

### 四个坑（都固化进 Dockerfile 了，但你要懂为什么）

| 坑 | 现象 | 修法 | 为什么 |
|---|---|---|---|
| apt 网络抖动卡死 | build 中途挂住 | `-o Acquire::*::Timeout=20 -o Acquire::Retries=1` | 容器里网络不稳，设超时+重试 |
| 国内源 update 404 | 拉不到包 | 换 TUNA 源，**删掉 `deb-src`** | 很多国内源不提供源码索引，`deb-src` 会 404 |
| 装了元包太重 | 多装 300+ 包 | 只装 `ros-jazzy-ros-gz-bridge` | 元包把用不到的全拉进来，慢且占空间 |
| `gz sim` 只打印帮助 | 世界起不来 | `GZ_CONFIG_PATH` 补 `/usr/share/gz` | 找不到 gazebo 的配置文件路径 |
| 无 GPU 黑屏 | 渲染失败 | `LIBGL_ALWAYS_SOFTWARE=1` + `GALLIUM_DRIVER=llvmpipe` | 强制 CPU 软渲染 |

还有个小细节：`verify.sh` 查版本要用 `gz sim --versions`，**裸的 `gz --versions` 会输出帮助文本**——这是 gz 命令的坑。

**验收标准**（`scripts/verify.sh` 全绿）：gz-sim 8.15.0、插件 `librobomini_sim_system.so`、`robomini_interfaces/robomini_sim` 包、四个关键话题都在。

---

## 3. 题 1：灯效识别（10 分）

### 考什么
从相机图里认出"待激活（pending）/ 已激活（active）"两种灯效，并在图上标注。

### 怎么做：三级判据

灯条是**自发光体**（蓝方 RGB(0,0.25,1.0)），在 HSV 里是高饱和高亮度（H≈110、S≈255、V≈255）；地面蓝线是**漫反射**，V 明显低。利用这个差别分三级过滤：

```
① 颜色：H∈[95,135], S≥120, V≥180
        └─ V 下限 180 排除地面蓝线；S 下限 120 排除灰白背景
② 几何：连通域面积 20~2000 px、外接框 ≤60 px
        └─ 地面标线是大面积长条，按面积/尺寸滤掉；开运算去孤立噪点
③ 状态：把灯条按质心间距 <55px 贪心聚成"靶"
        └─ 组内 ≥3 根 → pending；==2 根 → active
```

**关键代码骨架**：
```python
hsv = cv2.cvtColor(bgr, cv2.COLOR_BGR2HSV)
mask = cv2.inRange(hsv, (H_LO, S_MIN, V_MIN), (H_HI, 255, 255))
mask = cv2.morphologyEx(mask, cv2.MORPH_OPEN,
                        cv2.getStructuringElement(cv2.MORPH_RECT, (3, 3)))
# 连通域过滤：面积/外接框 → 灯条列表
# 贪心聚类：质心间距 < CLUSTER_DIST 归为同一靶
state = "pending" if n >= PENDING_MIN_BARS else "active"
```

### 为什么状态判据是"数根数"
不是拍脑袋，是**从 gz 插件的点亮逻辑反推**的：
- pending（待激活）：径向 2 根 + 切向 2 根**全亮** → 一组 4 根；
- active（已激活）：只剩切向 2 根亮 → 一组 2 根；
- off：全灭。

所以"4 根 = 待激活、2 根 = 已激活"是插件的物理事实，不是经验值。

### 坑与容错
- **云台转动时灯条会出视场**：4 根只拍到 3 根。所以判 pending 用 `≥3` 而不是 `==4`（`PENDING_MIN_BARS=3`）——这是**容错设计**，评委问起来要能说清。
- **交叉验证**：每 30 帧打印"识别结果 vs 裁判真值"，数量对得上就说明没瞎判。这招咱们本地版也用过（对比 666/555 的条数）。

### 跟本地 V1 对照（重要）

| | 本地 V1（你写的 C++） | 官方仿真版 |
|---|---|---|
| 阈值 | `[99,126,62]~[124,255,255]`（实测） | `H[95,135] S≥120 V≥180`（场景不同） |
| 判状态 | 数条数 **+ 横竖配比**（4条2横2竖） | 聚类后**数根数**（≥3 / ==2） |
| 目标 | 5 靶机构的灯条十字 | 同构，但多了地面蓝线干扰 |
| 共通 | **都是 HSV 抠蓝 → 连通域 → 数灯条 → 判状态** | 一模一样的思路 |

> 一句话：算法思想完全一样，只是场景变了、阈值和判据细节要跟着变。你本地那套功夫直接用得上。

---

## 4. 题 2：相机实时显示（10 分）

### 考什么
把相机画面接出来、实时显示（或录屏）。

### 怎么做
- `cv_bridge` 把 `/camera/image_raw`（gz 相机 1280×720@60Hz，与枪管同向）转成 OpenCV BGR 帧；
- 有 `DISPLAY` 时 `cv2.imshow`（按 `q` 退出）；无头/录屏时用 `cv2.VideoWriter` 写 mp4，退出 `release()` 落盘；
- 提交视频 `demo/video/aim_demo.mp4`：36 秒、1280×720@30fps。

```python
frame = self.bridge.imgmsg_to_cv2(msg, "bgr8")
annotated = annotate(frame, detect_lights(frame), info)
cv2.imshow("ROBOMINI Aim (q=quit)", annotated)   # 或 VideoWriter.write
```

### 跟本地 V2 对照
本地是 `VideoCapture(1, CAP_DSHOW)` 读 USB 摄像头；这里是订阅 ROS 话题。**本质都是"逐帧拿图 → 显示/录制"**，你踩过的 `waitKey(1)`、`empty()` 检查、`release()` 这些坑，在这套里同样成立。

---

## 5. 题 3：待激活靶位姿 + 枪管转角（10 分）

### 考什么
算出待激活靶在哪、枪管要转多少度才能瞄准。

### 跟本地 V3 对照（两种思路）
这是最有意思的一题——**官方版比你本地版"取巧"**：

| | 本地 V3（你写的） | 官方仿真版 |
|---|---|---|
| 靶位置怎么来 | **PnP**：从 4 个灯条像点反推三维位置 | **直接读 `/rune/state.target_angles`**，用机关几何公式还原 |
| 姿态 | solvePnP 解 rvec/tvec | 不需要（靶位由极角直接给出） |
| 转角 | yaw=atan2(tx,tz)、pitch=atan2(-ty,...) | 弹道解算 + 减实测角 |

> 为什么官方版能直接读角度：这是**仿真环境**，平台把靶的真值（极角）通过 `/rune/state` 公布出来了。真机上没有这个，就得像你本地版那样用 PnP 从图像反推。**两套都要会**：仿真里用真值省事，实战里靠视觉。

### 怎么做（三步）

**① 靶世界坐标**（机关几何：R=0.35m，蓝方轴心 `(0, -0.116, 0.928)`）
```
p_i = axis + (R·cosθ_i, 0, R·sinθ_i)
```
`θ_i` 来自 `/rune/state.target_angles[i]`，**已含转盘角 hub_angle**。

**② 云台转角**（枪口坐标 + 弹速 12 m/s，解弹道方程）
- yaw：水平 `atan2` 换算到接口约定（yaw=0 沿本方初始朝向）；
- pitch：解带重力补偿的弹道方程
```
dz = d·tanθ − g·d² / (2 v² cos²θ)     (d = 水平距离)
```
该函数在云台限位 `[-10°, +45°]` 内**单调**，所以**二分 80 次**必定收敛。

**③ 所需转角** = 解算角 − 实测角
```python
delta_yaw  = wrap_pi(yaw - self.gimbal_yaw)   # 用 wrap_pi 处理 ±180° 跨越
delta_pitch = pitch - self.gimbal_pitch
```

### 关键代码
```python
pending = [i for i, s in enumerate(st.target_states) if int(s) == 1]
idx = pending[0]                                   # 唯一待激活靶
positions = geometry.target_positions_from_angles(self.side, st.target_angles)
yaw, pitch = geometry.solve_ballistic(
    self.side, self.muzzle, positions[idx], speed=self.ball_speed)
delta_yaw  = geometry.wrap_pi(yaw - self.gimbal_yaw)
delta_pitch = pitch - self.gimbal_pitch
```

### 坑
- **别忘 `wrap_pi`**：角度是周期的，`350° - 10°` 应该是 `-20°` 而不是 `340°`，不 wrap 云台会绕远路。
- 弹道方程要**重力补偿**（`-g·d²/(2v²cos²θ)` 那一项），近靶区别不大，远靶不补偿就打高。
- `geometry.py` / `geometry.hpp` 是**纯函数模块不依赖 ROS**，可以单独单测——这是加分项，汇报时强调。

---

## 6. 题 4：部署闭环击打（40 分，大头）

### 考什么
把前三题接进 20 Hz 控制环，在仿真里把四阶段能量机关全打下来。

### 闭环策略（20 Hz，每 50 ms 一轮）

```
1. /rune/state 找唯一 pending 靶（target_states[i]==1）
2. 题3 解算 yaw/pitch
   ├─ 动靶（small 匀速 / big 正弦变速）要外推提前量：
   │    t = |p_target − p_muzzle| / v        （弹丸飞行时间）
   │    target_angles -= speed·t             （补偿这段时间里机关转过的角）
   └─ 再解算
3. 与实测角比较：|误差| > 1.5° → mode=1 瞄准；≤1.5° → mode=2 开火
4. 命中后裁判换靶；每阶段 5 靶打完 auto_advance 进下一阶段
   （fixed → random_fixed → small → big → ...），节点自动跟随
```

### 为什么动靶要"提前量"
弹丸飞过去要时间（t = 距离/12m/s），这段时间机关还在转。你瞄的是**现在的位置**，弹丸到的时候靶已经跑了。所以要把目标角度按 `speed·t` 往前推——**预判射击**，这是打移动靶的核心。

### 实测结果（fresh 容器、auto_advance、无限弹药）

| 指标 | 值 |
|---|---|
| `/score` 终值 | `mode_hits=[5,5,9,5], total=1100, balls_fired=24, penalty=0` |
| 用时 | 首个完整四阶段约 33 s |
| 命中率 | **24 发全中**（1 发/靶，含动靶首发命中），无超额扣分 |

裁判日志确认四阶段依次完成：
```
阶段/轮完成! mode=random_fixed round=0 auto_advanced=True
阶段/轮完成! mode=small         round=1 auto_advanced=True
阶段/轮完成! mode=big           round=2 auto_advanced=True
阶段/轮完成! mode=small         round=3 auto_advanced=True
```

### 运行命令
```bash
ros2 run robomini_aim aim_node --ros-args \
  -p use_sim_time:=true -p enable_display:=false \
  -p save_dir:=/sim/demo/video -p aim_tol_deg:=1.5
```

### 大坑：reset 会让仿真时间回退
`/sim/reset` 把 gz 世界时间归零，而 `launcher_node` 等常驻节点按**仿真时间**节流。时间回退 → 开火节流/状态错乱 → 实测出现大量脱靶弹。

**结论**：要复现"一发一中"，**重启仿真容器后直接跑 aim_node**，别在 reset 后热复用。这个坑一定要写进文档，不然评委会以为你算法不行。

---

## 7. 核心概念速查表

| 概念 | 一句话 | 用在哪 |
|---|---|---|
| HSV 高 V 阈值 | 自发光灯条 V 高、地面漫反射 V 低 → 用 V 下限分开 | 题1 |
| 贪心聚类 | 按质心距离把灯条聚成"靶" | 题1 |
| `PENDING_MIN_BARS=3` | 容错：4 根露 3 根仍判 pending | 题1 |
| `cv_bridge` | ROS 图像消息 ↔ OpenCV Mat | 题2 |
| 靶极角 `target_angles` | 平台公布的靶真值，直接还原世界坐标 | 题3 |
| 弹道方程 + 二分 | 重力补偿的单调函数，二分 80 次收敛 | 题3 |
| `wrap_pi` | 角度周期跨越处理 | 题3 |
| 提前量 `speed·t` | 补偿弹丸飞行时间内机关的转动 | 题4 |
| 20 Hz 闭环 | 50 ms 一轮：识别→解算→瞄准→开火 | 题4 |
| `auto_advance` | 裁判自动推进阶段，节点跟随 | 题4 |
| `use_sim_time` | 节点用仿真时间，reset 回退会乱 | 题4 坑 |
| 算法/平台解耦 | `geometry.hpp`/`light_detector.hpp` 无 ROS 依赖 | 全局加分项 |

---

## 8. 踩坑清单（复盘重点）

| 坑 | 后果 | 解法 |
|---|---|---|
| Ubuntu 22.04 装 Jazzy | gz-sim8 API 不兼容 | Docker 跑 `ros:jazzy-ros-base` |
| `deb-src` 没删 | apt update 404 | 换 TUNA 源并删 `deb-src` |
| 装 `ros-jazzy-ros-gz` 元包 | 多装 300+ 包 | 只装 `ros-gz-bridge` |
| `GZ_CONFIG_PATH` 缺路径 | `gz sim` 只打印帮助 | 补 `/usr/share/gz` |
| 无 GPU | 渲染黑屏 | `LIBGL_ALWAYS_SOFTWARE=1` + llvmpipe |
| `gz --versions` | 输出帮助文本 | 用 `gz sim --versions` |
| 灯条出视场 | 4 根只检 3 根 | `PENDING_MIN_BARS=3` 容错 |
| 忘 `wrap_pi` | 云台绕远路 | 转角差过 `wrap_pi` |
| 动靶不提前量 | 打移动靶脱靶 | `target_angles -= speed·t` |
| reset 后热复用 | 大量脱靶弹 | 重启容器再跑 |

---

*一句话收尾：你本地那套 V1/V2/V3 是"从零靠视觉算"，官方仿真版是"站在平台真值上做闭环"——算法内核相同，区别只是信息量。把这份笔记和你本地的代码对照着看，两套就都通了。*
