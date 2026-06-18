# Protocols 协议层

`src/protocols` 定义协议无关契约，以及 Modbus、MQTT、OPC UA、IEC 61499 和未来工业协议的抽象。

协议实现可通过基础设施适配器使用受控第三方依赖。领域层和应用层不得依赖厂商 SDK 或传输库。

Target：`hy_protocols`。
