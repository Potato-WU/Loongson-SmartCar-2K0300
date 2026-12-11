# 久久派部署环境自检设计

## 目标

生成一个独立的 `smartcar_env_selftest` LoongArch64 二进制，只验证代码从虚拟机交叉编译、上传到久久派、动态加载、读取配置、调用 OpenCV 4.10 基础功能和正常退出的完整链路。

本自检不访问摄像头、电机、舵机、编码器、测距传感器、GPIO、PWM、I2C、串口或帧缓冲。未连接扩展板和外设不影响结果。

## 检查项

1. 打印自检开始标记、进程架构、有效用户和当前工作目录。二进制能够打印该标记，即证明上传和执行阶段已经通过。
2. 检查当前目录可创建、读取并删除临时探针文件，确认应用目录具备正常文件读写能力，不改动现有配置。
3. 检查以下13个配置文件是否为可读普通文件，并能完整解析为有限数值：`kp`、`ki`、`kd`、`mortor_kp`、`mortor_ki`、`mortor_kd`、`start`、`showImg`、`destfps`、`foresee`、`saveImg`、`speed`、`servoMid`。
4. 打印每个配置文件的实际数值；缺失、不可读、空文件、尾随非空白字符、NaN或无穷值均记为失败。
5. 打印编译期和运行期 OpenCV 版本。版本主次号必须为4.10。
6. 在内存中创建图像，执行 `cvtColor` 和求和校验，不读取任何摄像头或文件，以验证 OpenCV core/imgproc 能真实执行。
7. 每项输出统一格式：`[PASS]`、`[FAIL]` 或 `[INFO]`，最后输出 `SELFTEST_RESULT=PASS` 或 `SELFTEST_RESULT=FAIL`。

## 安全与退出规则

- 不链接原 demo 的 `common_lib`，避免任何全局 GPIO/PWM 构造函数在 `main()` 前运行。
- 不创建硬件控制线程，不写入 `/dev` 或 `/sys`。
- 所有检查通过时返回0；任一必需检查失败时返回1。
- 自检失败也必须完成汇总并正常退出，不抛出未捕获异常。

## 构建与交付

- 使用现有 LoongArch GCC 8.3 rc1.6 工具链和目标 OpenCV 4.10交叉编译。
- 最终二进制只保留实际使用的 OpenCV `.410` 依赖，不包含 `.413`，不嵌入Windows构建路径RPATH。
- 交付文件名：`output/smartcar_env_selftest`。

## 验收

- 配置解析回归测试先在缺少实现时失败，再在实现后通过。
- 执行一次 `clean-first` 全量构建。
- 使用 `readelf` 验证 ELF64 LoongArch、`/lib64/ld.so.1`、OpenCV `.410` 依赖及无RPATH。
- 使用符号和字符串检查确认二进制不包含项目硬件控制类及 `/sys/class/gpio`、`/sys/class/pwm`、摄像头设备路径。
