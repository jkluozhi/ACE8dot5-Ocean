# ACE8dot5 · Ocean
UE 5.8 海上空战原型。这里选取三个容易影响关卡稳定性的环节，展示 C++ 运行时逻辑和 Unreal Python 编辑器工具。

## 从关卡进入战斗
1. [镜头生成](Scripts/build_ocean_intro.py) 先核对地图路径、四架敌机和长机类型。目标序列已存在时中止，避免覆盖编辑结果。脚本创建 30 fps 的七秒序列，三段镜头共用场内飞机。
2. [过场校验](Scripts/verify_ocean_intro.py) 逐帧查找有效镜头，检查相机和长机的距离。关闭序列后再次读取坐标，要求四架飞机的位置偏差均小于 1 cm。
3. [目标组件](Source/TGTComponent.cpp) 通过 World 子系统维护弱引用集合。退出时注销目标并解绑伤害事件。生命值归零后由 GameMode 记录击落，组件销毁宿主。
4. [敌机基类](Source/EnemyAircraftBase.cpp) 与 [Shadow 22](Source/EnemyShadow22.cpp) 展示敌机行为。[地图检查](Scripts/verify_ocean.py) 用于核对关卡和 GameMode。

## 复现条件
这是代码选集，缺少完整游戏模块、蓝图、地图、模型和音频，无法单独编译。脚本依赖原工程和 Unreal Python。验证时在独立编辑器进程打开 /Game/chapter/Ocean，使用 -ExecutePythonScript 指定对应验证脚本。生成脚本会写入序列资产，请在工程副本中运行。
