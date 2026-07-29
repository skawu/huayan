# 安装、部署与打包策略

## 当前 install 问题的根因

当前项目历史上更多围绕页面开发和 QML smoke-test 组织，安装链没有被当成正式产品主线收口，导致：

- 未显式指定 `CMAKE_INSTALL_PREFIX` 时，会沿用 CMake 平台默认前缀
- Windows 上默认前缀可能落到系统目录或受权限限制路径
- install / deploy / package 三条链路没有被明确分层
- 构建脚本虽然能绕开部分问题，但没有形成项目级统一策略

## 开发态 install 策略

- 默认安装目录统一收口到 `build/install`
- `qml.exe` 验证链只做 smoke-test，不承担正式安装语义
- 开发者可以继续显式传入 `-DCMAKE_INSTALL_PREFIX=...` 覆盖默认值
- 顶层 `build.cmd`（Windows 唯一公开入口；Linux/macOS 等价调用 `python3 tools/build/huayan_build.py`）默认安装目录统一到 `build/install`

## 发布态 deploy 策略

- 正式发布链应从顶层 CMake 触发，而不是直接跑 QML 文件
- Designer / Runtime 都通过 `qt_generate_deploy_qml_app_script()` 生成 deploy 脚本
- deploy 的目标是把 Qt 运行库、QML 依赖和应用本体收敛到可分发目录
- 当前已落第一版 deploy 骨架，后续再按平台细化

## Windows 打包策略

- 当前第一版可执行骨架：`install + deploy + CPack ZIP`
- 近一步发布形态建议：
  - 开发包：ZIP
  - 安装包：NSIS 或 WiX
- 当前阶段先保证 ZIP 包和 deploy 目录可生成，再进入安装器形态

## Ubuntu / Debian 打包策略

- 当前第一版建议：`install + deploy + CPack TGZ`
- 后续发布形态建议：DEB
- 需要后续补齐：
  - 依赖声明
  - 桌面启动项
  - 图标与系统集成

## CentOS / RPM 打包策略

- 当前第一版建议：`install + deploy + CPack TGZ`
- 后续发布形态建议：RPM
- 需要后续补齐：
  - SPEC 或 CPack RPM 细化配置
  - 运行时依赖声明

## 普通 Linux 本地 install 策略

- 普通 Linux 本地开发环境默认仍安装到 `build/install`
- 只有用户显式指定前缀时，才安装到其他位置
- 这条链路主要服务本地联调、CI 产物和便携部署

## install / deploy / package 三者边界

### install

- 把构建产物安装到目标前缀
- 关注目录结构是否正确
- 对当前项目来说，`qt_generate_deploy_qml_app_script()` 也是在 install 阶段执行
- 因此 `cmake --build` 后的 `build/.../bin` 不能默认视为可直接运行目录

### deploy

- 补齐运行依赖
- 关注目标目录是否可直接运行
- 当前 Runtime/Designer 的有效运行验证目录，应优先使用 `cmake --install` 后的目录

### package

- 基于 install / deploy 结果生成可分发包
- 关注交付形态而不是开发态目录本身

## 当前已具备什么

- 顶层 CMake 已统一控制默认安装前缀
- Designer / Runtime 已接入第一版 deploy 脚本生成
- 顶层 CPack 骨架已建立
- 构建脚本默认安装目录已统一到 `build/install`

## 当前还缺什么

- 更成熟的 Windows 安装器策略（NSIS / WiX）
- Linux DEB / RPM 细化配置
- install 后自动校验与产物目录规范化
- 发布物命名、版本号、渠道标记的统一策略

## 下一轮如何继续落地

1. 验证 deploy 目录内容是否满足双应用运行
2. 补第一版 CPack 平台差异配置
3. 为 Windows / Debian / RPM 分别收口打包规则
4. 把发布链纳入 CI 主线
