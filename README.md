# HospitalApp —— 医院诊疗系统用户信息管理

东莞理工学院《Qt 应用程序开发》实验三。用 Qt Widgets + Qt SQL(SQLite) 实现一个
MVC 结构的桌面程序：登录校验、患者信息增删改查、医生与科室管理、用户操作记录。

## 功能

- 登录校验：查 `User` 表，账号或密码错误给出提示，登录/退出均写入操作记录
- 患者管理：列表显示、按姓名/身份证/手机号查询、新增、修改、删除（删除二次确认）
- 医生管理：`QSqlRelationalTableModel` 关联科室表，科室列自动变下拉框
- 科室管理：表格内直接增删改
- 操作记录：联表显示操作人，按时间倒序
- 界面底部状态栏与欢迎页显示开发者姓名、学号、班级

## 结构（MVC）

```
dbmanager.*      数据库连接、当前登录用户、操作日志（单例）
mainwindow.*     QStackedWidget 多页面 + 代码化工具栏 + 样式表
loginpage.*      登录页
welcomepage.*    功能导航页
patientpage.*    患者管理（QSqlTableModel + QTableView + 自定义代理）
patientdialog.*  新增/修改患者表单，含必填与格式校验
doctorpage.*     医生管理（QSqlRelationalTableModel + QSqlRelationalDelegate）
departmentpage.* 科室管理
historypage.*    操作记录（QSqlQueryModel + 联表查询）
delegates.*      性别、日期两个自定义代理
demo.*           一键演示模式，自动走流程并截图（仅 --demo 时启用）
data/schema.sql  建表脚本与初始数据
```

Model 层由 `QSqlTableModel` / `QSqlRelationalTableModel` / `QSqlQueryModel` 承担，
View 层是 `QTableView`，本工程里的各个 Page 类只做交互与状态处理，属于 Controller。

## 构建

```
qmake HospitalApp.pro CONFIG+=release
mingw32-make -j8
```

要求 Qt 6.x（MinGW 版本，含 Qt SQL 模块）+ 对应 MinGW 工具链。
编译出的 exe 与 `data/hospital.db` 保持相对目录关系即可运行；
也可以用环境变量 `HOSPITAL_DB` 指定数据库路径。

## 演示模式

```
HospitalApp.exe --demo <输出目录>
```

程序会自动完成登录、查询、新增、修改、删除、切换页面、退出登录，并把每一步界面
保存为 PNG，用于实验报告取材与回归自测。

## 数据库

SQLite 单文件 `data/hospital.db`，五张表：`User`、`Department`、`Doctor`、`Patient`、`History`。
建表脚本见 `data/schema.sql`，初始账号 `admin / 123456`。
