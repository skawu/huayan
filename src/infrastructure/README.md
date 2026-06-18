# Infrastructure 基础设施层

`src/infrastructure` 保存文件、网络、持久化、操作系统能力和受控第三方依赖的适配实现。

具体适配器实现内层定义的接口。依赖必须通过已复核的 wrapper、submodule 或显式离线 archive 引入，不允许隐式系统依赖和默认联网下载。

Target：`hy_infrastructure`。
