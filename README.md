# MemoDesktop

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=c%2B%2B&logoColor=white)
![Qt Widgets](https://img.shields.io/badge/Qt-Widgets-41CD52?logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?logo=cmake&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?logo=windows&logoColor=white)

一个基于 `Qt Widgets + CMake` 的桌面备忘录工具，主打轻量、常驻桌面、打开即写、多便签独立窗口与本地持久化。

项目当前以 Windows 桌面场景为主，围绕卡片式便签 UI、富文本编辑、主题切换、回收站和托盘交互进行了实现。

![设计参考图](./UI%20高保真图.png)

## 项目简介

MemoDesktop 希望提供一种比传统笔记软件更轻、更快的记录方式：

- 每张便签都是独立窗口，可同时打开多张
- 关闭后自动保存，无需手动保存按钮
- 支持基础富文本、待办清单、无序列表和图片插入
- 支持软删除与回收站恢复，降低误删风险
- 支持多主题和自定义配色，每张便签可单独设置
- 支持托盘常驻、关闭提醒和语言切换

## 当前特性

- 多便签独立窗口
- 无边框卡片式便签 UI
- 标题栏拖拽、窗口四边拉伸
- 置顶、最小化、关闭提醒
- 托盘菜单与托盘常驻
- 富文本编辑
- 待办清单与无序列表
- 字体、字号、粗体、斜体、下划线、对齐、颜色、系统字体
- 正文插入本地图片
- 支持从剪贴板粘贴图片
- 实时自动保存
- 字数统计
- 回收站、恢复、永久删除
- 多主题预设与自定义主题
- 中英文界面切换
- 语言切换立即生效

## 技术栈

- `C++17`
- `Qt 5 Widgets`
- `Qt LinguistTools`
- `CMake 3.16+`

## 已实现的数据持久化

程序运行后会在可执行文件目录下自动创建 `data` 目录，当前持久化结构如下：

```text
data/
├─ notes.json
├─ MemoDesktop.ini
└─ images/
```

- `notes.json`：便签内容、主题、窗口位置与尺寸等数据
- `MemoDesktop.ini`：界面设置、关闭行为、语言选项等配置
- `images/`：正文中插入或粘贴的图片资源

说明：

- 当前使用“程序目录下的 `data` 文件夹”作为存储根目录
- 开发环境下使用最方便
- 如果未来安装到 `Program Files`，可能需要考虑写权限问题

## 构建环境

建议环境：

- Windows 10 / 11
- Visual Studio 2022 或其他可用的 C++ 工具链
- Qt 5.x，并包含 `Widgets` 与 `LinguistTools`
- CMake 3.16 及以上

项目已在 CMake 中处理以下事项：

- 启用 `AUTOMOC`、`AUTOUIC`、`AUTORCC`
- MSVC 下启用 `/utf-8`
- 自动生成并拷贝翻译文件 `.qm`
- Windows 可执行文件带应用图标
- 使用 `WIN32` 子系统，启动时不弹控制台

## 构建方式

### 使用 Visual Studio 2022

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

构建完成后，可执行文件通常位于：

```text
build/Release/MemoDesktop.exe
```

如果需要调试版本：

```bash
cmake --build build --config Debug
```

### 使用 Qt Creator / CLion

- 用 CMake 项目方式直接打开仓库根目录
- 确保 Kit 绑定到可用的 Qt 5 环境
- 首次配置成功后直接编译运行即可

## 运行说明

- 首次启动会自动创建一张默认便签
- 新建便签、编辑内容、切换主题、移动窗口都会自动保存
- 点击右上角关闭时，可选择“最小化到托盘”或“直接退出”
- 托盘菜单支持新建便签、显示全部便签、打开回收站、切换界面语言和退出程序

## 国际化

当前已接入 Qt 国际化链路，仓库中包含：

- `translations/MemoDesktop_zh_CN.ts`
- `translations/MemoDesktop_en.ts`

构建时会自动生成 `.qm` 文件并复制到输出目录下的 `translations` 文件夹中。

当前支持：

- 跟随系统
- 简体中文
- English

并且已实现以下即时刷新能力：

- 托盘菜单即时刷新
- 已打开便签窗口即时刷新
- 回收站即时刷新
- 已打开的字体面板、主题面板、回收菜单即时刷新
- 已打开的关闭确认弹窗即时刷新

## 项目结构

```text
MemoDesktop/
├─ assets/                 图标素材
├─ resources/              Qt 资源与 Windows 图标资源
├─ src/
│  ├─ AppController.*      应用生命周期、托盘、语言、关闭行为协调
│  ├─ NoteRepository.*     便签数据与图片持久化
│  ├─ NoteTypes.h          便签数据结构与默认值
│  ├─ NoteWindow.*         单张便签窗口与主要交互
│  ├─ RecycleBinDialog.*   回收站窗口
│  └─ ThemeManager.h       主题定义与主题列表
├─ translations/           Qt 翻译源文件
├─ PRD.md                  产品需求文档
├─ UI 高保真图.png         设计参考图
└─ CMakeLists.txt          构建入口
```

## 设计目标

这个项目并不是一个“全功能笔记软件”，而是一个更偏桌面轻量记录的工具。当前更关注以下方向：

- 打开即写，减少层级
- 视觉上更贴近真实便签卡片
- 高使用频率功能放在主界面
- 数据完全本地存储
- 在易用性和实现复杂度之间保持平衡

## 后续可扩展方向

- 全局快捷键快速新建便签
- 开机启动
- 搜索与筛选
- 标签管理
- 导出文本或图片
- 更丰富的富文本能力
- 多图插入与更完善的图片排版

## 开发文档

- 产品需求文档：`PRD.md`
- 设计参考图：`UI 高保真图.png`

## 发布建议

- 提交仓库前先确认 `build/`、`data/` 等运行产物不会进入版本控制
- 如果准备公开开源，建议补充明确的 License 文件
- 如果准备发布 Release，建议补充实际运行截图和预编译包
- 如果后续仓库地址确定，还可以继续补 GitHub Actions、Release Badge 和下载链接

## 状态说明

当前仓库处于可持续迭代阶段，功能已具备日常使用基础，但仍会继续围绕以下方向优化：

- 视觉细节打磨
- 交互体验统一
- 国际化覆盖完整度
- 代码结构和模块职责收口

## License

本项目使用 `MIT License` 开源，详见 `LICENSE`。
