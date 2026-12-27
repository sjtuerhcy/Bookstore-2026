# Bookstore GUI 架构说明

## 模块

- `src/`、`include/`：原主体逻辑、权限、磁盘索引与持久化。
- `frontend/main.cpp`：原有 CLI，目标名 `code`。
- `gui/bookstore_adapter.*`：复用现有参数验证，转换结构化操作到命令接口，并捕获输出。
- `gui/main.cpp`：应用启动、资源加载、数据目录锁、登录与主窗口生命周期。
- `gui/dialogs/`：登录、注册和账户切换，沿用先前已验证的代码。
- `gui/mainwindow.*`：会话导航、角色权限、页面生命周期。
- `gui/pages/book_page.*`：图书查询、购买、管理和库存四个模式。
- `gui/pages/operations_page.*`：账户表单、财务及日志报告。
- `gui/resources/`：Qt 资源与样式。
- `gui/tests/adapter_smoke.cpp`：真实后端适配层自动测试。

CMake 默认只构建 CLI，不依赖 Qt。打开 `BUILD_GUI` 后才查找 Qt6 并增加 GUI 目标。
两个前端共用 `bookstore_core`。主体只新增只读会话查询接口（若之前已存在则保留）。

## Code Review 要点

1. GUI 不直接操作数据文件，不重新实现权限规则。
2. `BookstoreAdapter` 是纯 C++，不依赖 Qt；使用原校验函数及命令处理入口。
3. RAII 输出捕获保证作用域结束时恢复 `std::cout`。
4. 图书表格按后端六列输出解析；实际金额由后端提供。
5. 登录栈与选书状态以原后端为准。
6. 切换账户时重新创建页面，清除之前角色的数据与控件。
7. 只在 GUI 启用时链接 Qt；保留命令行评测程序。
8. 已知局限：全局输出流重定向不适用于并行调用，报告沿用文本格式，未提供 CLI/GUI 跨进程共享锁。
