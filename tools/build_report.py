# -*- coding: utf-8 -*-
"""把实验三的内容填进学校模板，另存为新的 docx（模板本身不动）。
用法: python build_report.py <模板路径> <输出路径>
"""
import copy
import sys

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Cm, Pt
from docx.text.paragraph import Paragraph

SRC = sys.argv[1]
DST = sys.argv[2]
SHOTS = r"C:\Users\11479\WorkBuddy\2026-11-23-19-54-30\HospitalApp\shots"

doc = Document(SRC)
cell = doc.tables[0].rows[4].cells[0]


def set_cell_text(row, col, text, size=10.5):
    c = doc.tables[0].rows[row].cells[col]
    p = c.paragraphs[0]
    run = p.add_run(text)
    run.font.size = Pt(size)
    run.font.name = "宋体"
    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")


class Cursor:
    """在某个段落后顺序追加内容，游标始终指向最后插入的段落。"""

    def __init__(self, par):
        self.el = par._p
        self.parent = par._parent

    def _new(self):
        p = OxmlElement("w:p")
        self.el.addnext(p)
        self.el = p
        return Paragraph(p, self.parent)

    def text(self, s, indent=True, size=10.5, mono=False, align=None, space=0):
        par = self._new()
        pf = par.paragraph_format
        pf.space_before = Pt(space)
        pf.space_after = Pt(0)
        pf.line_spacing = 1.0 if mono else 1.5
        if indent:
            pf.first_line_indent = Pt(size * 2)
        if align is not None:
            par.alignment = align
        run = par.add_run(s)
        run.font.size = Pt(size)
        if mono:
            run.font.name = "Consolas"
            run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
        else:
            run.font.name = "宋体"
            run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
        return par

    def code(self, lines):
        for line in lines:
            self.text(line if line else " ", indent=False, size=9, mono=True)

    def image(self, name, width=16.0, caption=""):
        par = self._new()
        par.alignment = WD_ALIGN_PARAGRAPH.CENTER
        par.paragraph_format.space_before = Pt(4)
        par.paragraph_format.space_after = Pt(0)
        par.add_run().add_picture(f"{SHOTS}\\{name}", width=Cm(width))
        if caption:
            cap = self._new()
            cap.alignment = WD_ALIGN_PARAGRAPH.CENTER
            cap.paragraph_format.space_after = Pt(6)
            r = cap.add_run(caption)
            r.font.size = Pt(9)
            r.font.name = "宋体"
            r._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")


# ---------------------------------------------------------------- 表头信息
set_cell_text(1, 1, "翁丞贤")
set_cell_text(1, 3, "2023415100130")
set_cell_text(1, 5, "24软件工程4班")
set_cell_text(2, 1, "8B303")
set_cell_text(2, 3, "2026.11.23")

# 实验条件按本机实际环境写准确
for par in cell.paragraphs:
    if par.text.strip().startswith("软件条件"):
        for r in par.runs:
            r.text = ""
        par.runs[0].text = "软件条件：Qt 6.11.2（本机实际环境，代码兼容 6.7.x），Navicat Premium 17，Git"

paras = cell.paragraphs
# 重新取一次（上面的文本改动不影响索引）
step_anchors = {}
for i, par in enumerate(paras):
    t = par.text.strip()
    if t == "主要代码及运行结果截图":
        step_anchors.setdefault("placeholders", []).append(i)

placeholder_idx = step_anchors["placeholders"]          # [36, 38, 40, 42, 44, 46, 48]
github_idx = next(i for i, p in enumerate(paras) if p.text.strip() == "提交github上与实验3相关日志")
test_idx = next(i for i, p in enumerate(paras) if p.text.strip().startswith("录制测试视频"))
summary_idx = next(i for i, p in enumerate(paras) if p.text.strip().startswith("出错分析"))

# ================================================================ 1 设计数据库
c = Cursor(paras[placeholder_idx[0]])
c.text("按照实验给出的参考模型，在 Navicat 里新建 SQLite 连接，数据库文件放在工程的 data/hospital.db，"
       "然后用查询编辑器执行建表脚本，一次建好 User、Department、Doctor、Patient、History 五张表并写入初始数据。"
       "字段长度按“调整至合适大小”的要求重新设定：身份证 18 位、姓名 50、手机号 11、操作内容 200；"
       "Patient 的主键仍是 VARCHAR(32)，存的是程序生成的“P+时间戳”，方便以后分库时迁移；"
       "History 的主键改成自增整数，按 ID 倒序就是操作时间倒序；Doctor 的 DEPARTMENT_ID 外键指向 Department，"
       "History 的 USER_ID 外键指向 User；另外给 Patient 的 NAME、ID_CARD 和 History 的 TIMESTAMP 建了索引。")
c.text("核心建表语句（data/schema.sql 节选）：")
c.code([
    "CREATE TABLE Patient (",
    "    ID                VARCHAR(32) NOT NULL PRIMARY KEY,",
    "    ID_CARD           VARCHAR(18) NOT NULL UNIQUE,",
    "    NAME              VARCHAR(50) NOT NULL,",
    "    SEX               INTEGER     NOT NULL DEFAULT 0,",
    "    DOB               DATE,",
    "    HEIGHT            REAL,",
    "    WEIGHT            REAL,",
    "    MOBILEPHONE       VARCHAR(11),",
    "    AGE               INTEGER,",
    "    CREATEDTIMESTAMP  DATETIME DEFAULT CURRENT_TIMESTAMP",
    ");",
    "CREATE INDEX idx_patient_name   ON Patient(NAME);",
    "CREATE INDEX idx_patient_idcard ON Patient(ID_CARD);",
])
c.text("在 Navicat 中执行脚本后，对象列表里可以看到五张表，Patient 表有 5 条初始数据，"
       "表设计器里字段类型、非空和主键都符合预期。")
c.image("01_navicat_tables.png", 16.0, "图1  Navicat 中建好的五张表")
c.image("03_navicat_patient_design.png", 16.0, "图2  Patient 表结构设计")
c.image("02_navicat_patient_data.png", 16.0, "图3  Patient 表初始数据")

# ================================================================ 2 初步UI
c = Cursor(paras[placeholder_idx[1]])
c.text("界面按参考图做成浅灰底、白色卡片的风格，主窗口是 QMainWindow，顶部工具栏用代码构建，"
       "左边是返回按钮，中间是当前页面标题，右边是退出登录；底部状态栏右侧固定显示开发者姓名、学号和班级。"
       "所有页面共用一个全局样式表，放在 MainWindow::applyStyle 里，按钮按 role 属性分成 primary、ghost、entry 三类，"
       "以后加页面直接复用，不用重复写颜色。")
c.code([
    "m_actBack = m_topBar->addAction(QStringLiteral(\"← 返回\"));",
    "m_actBack->setObjectName(\"actBack\");",
    "m_actBack->setShortcut(QKeySequence(Qt::AltModifier | Qt::LeftArrow));",
    "",
    "auto *leftSpacer = new QWidget(this);",
    "leftSpacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);",
    "m_topBar->addWidget(leftSpacer);          // 弹性空白把标题顶到中间",
    "",
    "m_titleLabel = new QLabel(QStringLiteral(\"登录\"), this);",
    "m_titleLabel->setObjectName(\"topTitle\");",
    "m_titleLabel->setAlignment(Qt::AlignCenter);",
    "m_topBar->addWidget(m_titleLabel);",
    "",
    "m_actLogout = m_topBar->addAction(QStringLiteral(\"退出登录\"));",
])
c.text("登录页和功能导航页的最终效果：登录页是居中的白色卡片，导航页四个入口按钮横排，"
       "底部一行显示当前用户与开发者信息。")
c.image("10_login.png", 16.0, "图4  登录页")
c.image("11_welcome.png", 16.0, "图5  功能导航页")

# ================================================================ 3 界面切换
c = Cursor(paras[placeholder_idx[2]])
c.text("界面切换用 QStackedWidget，六个页面一次性创建好按顺序装进去，用枚举当索引，"
       "页面自己不负责跳转，只发信号，MainWindow 收到后统一调 showPage()：切页的同时刷新数据、"
       "改顶部标题、控制返回和退出按钮显示与否。这样“从哪进、退到哪”的逻辑只写一处。")
c.code([
    "m_stack->addWidget(m_login);        // 0",
    "m_stack->addWidget(m_welcome);      // 1",
    "m_stack->addWidget(m_patient);      // 2",
    "m_stack->addWidget(m_doctor);       // 3",
    "m_stack->addWidget(m_department);   // 4",
    "m_stack->addWidget(m_history);      // 5",
    "",
    "connect(m_welcome, &WelcomePage::openPatient, this, [this] { showPage(PagePatient); });",
    "connect(m_welcome, &WelcomePage::openHistory, this, [this] { showPage(PageHistory); });",
    "",
    "void MainWindow::showPage(Page page)",
    "{",
    "    m_stack->setCurrentIndex(page);",
    "    updateChrome(page);              // 标题、返回/退出按钮可见性",
    "    if (page == PagePatient)  m_patient->refresh();",
    "    if (page == PageHistory)  m_history->refresh();",
    "}",
])
c.text("进入患者管理后的界面如下，表格铺满中间区域，工具栏上是查询框和四个操作按钮。")
c.image("12_patient_list.png", 16.0, "图6  患者管理页")

# ================================================================ 4 数据库支持
c = Cursor(paras[placeholder_idx[3]])
c.text("数据库访问统一收在 DBManager 单例里，界面层不直接 new QSqlDatabase。程序启动时先找库文件，"
       "依次尝试 exe 同级的 data、上一级、上两级和当前目录，都找不到就返回错误信息；"
       "也可以用环境变量 HOSPITAL_DB 指定别的路径，方便做异常测试。连接成功后再查一次 sqlite_master，"
       "确认 Patient 表在，避免只拷了个空文件时程序带病运行。连不上就由 main 弹框提示并退出，不会每个页面各报一次错。")
c.code([
    "bool DBManager::open(const QString &dbPath)",
    "{",
    "    const QString path = dbPath.isEmpty() ? databasePath() : dbPath;",
    "    if (!QFileInfo::exists(path)) {",
    "        m_lastError = QStringLiteral(\"数据库文件不存在：\\n%1\\n\");   // 由 main 弹框",
    "        return false;",
    "    }",
    "    QSqlDatabase db = QSqlDatabase::contains(\"hospital_conn\")",
    "        ? QSqlDatabase::database(\"hospital_conn\")",
    "        : QSqlDatabase::addDatabase(\"QSQLITE\", \"hospital_conn\");",
    "    db.setDatabaseName(path);",
    "    if (!db.open()) { m_lastError = db.lastError().text(); return false; }",
    "    QSqlQuery check(db);",
    "    if (!check.exec(\"SELECT COUNT(*) FROM sqlite_master WHERE type='table' AND name='Patient'\")",
    "        || !check.next() || check.value(0).toInt() == 0) {",
    "        m_lastError = QStringLiteral(\"数据库已打开，但缺少业务表\");",
    "        db.close();",
    "        return false;",
    "    }",
    "    return true;",
    "}",
])
c.text("把库文件路径指向一个不存在的目录后再启动，程序会直接给出明确提示并退出，不会带着坏连接进主界面：")
c.image("30_db_fail.png", 13.0, "图7  数据库连接失败提示")

# ================================================================ 5 登录控制
c = Cursor(paras[placeholder_idx[4]])
c.text("登录先把空值拦住，再用 USERNAME + PASSWORD 去查 User 表，查不到就提示“用户名或密码错误”，"
       "同时把这次失败写进操作记录（这时还没有用户身份，USER_ID 写 NULL）；查到了把用户 ID 和姓名存进 DBManager，"
       "再发 loginSucceeded，由主窗口切到导航页。退出登录会二次确认，确认后记录一条日志并清空当前用户与输入框。")
c.code([
    "void LoginPage::doLogin()",
    "{",
    "    const QString name = m_user->text().trimmed();",
    "    const QString pwd  = m_pwd->text();",
    "    if (name.isEmpty() || pwd.isEmpty()) {",
    "        setHint(QStringLiteral(\"用户名和密码不能为空\"));",
    "        return;",
    "    }",
    "    QSqlQuery q(QSqlDatabase::database(\"hospital_conn\"));",
    "    q.prepare(\"SELECT ID, FULLNAME FROM \\\"User\\\" WHERE USERNAME = ? AND PASSWORD = ?\");",
    "    q.addBindValue(name);",
    "    q.addBindValue(pwd);",
    "    if (!q.exec()) { setHint(q.lastError().text()); return; }",
    "    if (!q.next()) {                       // 账号或密码错",
    "        DBManager::instance().logEvent(QStringLiteral(\"登录失败：用户名 %1\").arg(name));",
    "        setHint(QStringLiteral(\"用户名或密码错误，请重新输入\"));",
    "        return;",
    "    }",
    "    DBManager::instance().setCurrentUser(q.value(0).toString(), q.value(1).toString());",
    "    emit loginSucceeded(q.value(0).toString(), q.value(1).toString());",
    "}",
])
c.text("用错误密码登录时，错误提示直接显示在卡片下方，密码框内容全选，方便直接重输：")
c.image("31_login_wrong.png", 16.0, "图8  错误密码提示")

# ================================================================ 6 列表/查询/删除
c = Cursor(paras[placeholder_idx[5]])
c.text("患者列表用 QSqlTableModel 直接绑到 QTableView，编辑策略是 OnManualSubmit，改完点保存才提交，"
       "出错能整体回滚。视图设置成整行单选、双击可编辑、交替行色，性别列挂 SexDelegate 把 0/1 显示成“女/男”，"
       "出生日期列挂 DateDelegate 用日历控件录入。查询是把关键字拼进 setFilter，同时匹配姓名、身份证和手机号，"
       "拼之前把单引号转义成两个，避免关键字带引号时 SQL 报错；查不到就提示并清掉选中行，界面不会停在旧状态。")
c.code([
    "void PatientPage::onSearch()",
    "{",
    "    const QString kw = m_search->text().trimmed();",
    "    if (kw.isEmpty()) {",
    "        m_model->setFilter(QString());",
    "    } else {",
    "        QString safe = kw;",
    "        safe.replace(\"'\", \"''\");        // 单引号转义，避免拼接出错",
    "        m_model->setFilter(QString(\"NAME LIKE '%%1%' OR ID_CARD LIKE '%%1%' \"",
    "                                   \"OR MOBILEPHONE LIKE '%%1%'\").arg(safe));",
    "    }",
    "    m_model->select();",
    "    if (m_model->rowCount() == 0)",
    "        emit statusMessage(QStringLiteral(\"没有找到匹配的患者记录\"));",
    "}",
])
c.text("删除是先在表格里选中一行，点删除弹自定义按钮的确认框，确认后 removeRow + submitAll，"
       "提交失败就 revertAll 并把 SQL 错误原样显示出来。")
c.code([
    "QMessageBox box(QMessageBox::Question, QStringLiteral(\"删除确认\"),",
    "                QStringLiteral(\"确定要删除患者“%1”（ID %2）吗？\\n删除后不可恢复。\").arg(name, id),",
    "                QMessageBox::NoButton, this);",
    "QPushButton *yes = box.addButton(QStringLiteral(\"确定删除\"), QMessageBox::AcceptRole);",
    "box.addButton(QStringLiteral(\"取消\"), QMessageBox::RejectRole);",
    "box.exec();",
    "if (box.clickedButton() != yes) return;          // 取消就什么都不做",
    "",
    "m_model->removeRow(row);",
    "if (!m_model->submitAll()) {",
    "    const QString err = m_model->lastError().text();",
    "    m_model->revertAll();                         // 失败回滚，库和界面保持一致",
    "    QMessageBox::warning(this, QStringLiteral(\"删除失败\"), err);",
    "    return;",
    "}",
])
c.text("按姓名模糊查“陈”只剩一条，状态栏同步显示选中记录的身份证和手机号：")
c.image("13_patient_search.png", 16.0, "图9  查询命中")
c.text("查一个不存在的关键字，记录数变成 0 条并给出提示，表格不会残留上一次的结果：")
c.image("14_patient_search_none.png", 16.0, "图10  查询无结果")
c.text("删除前必须过一次确认框，确认按钮是“确定删除”，避免误点：")
c.image("19_patient_delete_confirm.png", 13.5, "图11  删除确认")

# ================================================================ 7 添加与修改
c = Cursor(paras[placeholder_idx[6]])
c.text("新增时主键由程序生成（P + 时间戳），表单里只读展示，不让手填；保存前统一校验：姓名不能为空、"
       "身份证必须是 18 位且末位可为 X、身份证不能和已有记录重复、手机号要么留空要么 11 位。"
       "校验通过才 insertRecord + submitAll，提交失败同样回滚并把错误抛给用户。新增成功后重新 select，"
       "再按 ID 找到这条记录选中，用户能立刻看到刚加的那一行。")
c.code([
    "bool PatientDialog::validateInputs()",
    "{",
    "    if (m_name->text().trimmed().isEmpty()) {",
    "        QMessageBox::warning(this, QStringLiteral(\"校验未通过\"), QStringLiteral(\"姓名不能为空。\"));",
    "        return false;",
    "    }",
    "    static const QRegularExpression idPattern(\"^\\\\d{17}[\\\\dXx]$\");",
    "    if (!idPattern.match(m_idCard->text().trimmed()).hasMatch()) {",
    "        QMessageBox::warning(this, QStringLiteral(\"校验未通过\"), QStringLiteral(\"身份证号格式不正确\"));",
    "        return false;",
    "    }",
    "    if (idCardExists(m_idCard->text().trimmed())) {",
    "        QMessageBox::warning(this, QStringLiteral(\"校验未通过\"), QStringLiteral(\"该身份证号已存在\"));",
    "        return false;",
    "    }",
    "    return true;",
    "}",
])
c.text("修改走同一个对话框，用 setRecord 覆盖整行，但 CREATEDTIMESTAMP 保留原值下来，不会被改成当前时间；"
       "提交后同样重新查询并按 ID 定位，界面上看到的就是数据库里的新值。")
c.code([
    "const QSqlRecord oldRec = m_model->record(row);",
    "PatientDialog dlg(PatientDialog::EditMode, oldRec, this);",
    "if (dlg.exec() != QDialog::Accepted) return;",
    "",
    "QSqlRecord newRec = dlg.patientRecord();",
    "newRec.setValue(\"CREATEDTIMESTAMP\", oldRec.value(\"CREATEDTIMESTAMP\"));   // 建档时间不动",
    "m_model->setRecord(row, newRec);",
    "if (!m_model->submitAll()) { m_model->revertAll(); return; }",
    "m_model->select();",
    "selectById(newRec.value(\"ID\").toString());      // 刷新后仍选中这一行",
])
c.text("新增对话框把 ID、姓名、身份证、性别、出生日期、身高体重、手机号、年龄排成两列，"
       "选完出生日期年龄自动算出来：")
c.image("15_patient_add_dialog.png", 13.0, "图12  新增患者对话框")
c.text("保存后列表多出一条“郑一鸣”，并且自动选中：")
c.image("16_patient_added.png", 16.0, "图13  新增后的列表")
c.text("再对这条记录做修改，把体重从 70.5 改成 72.5、手机号换成 13900139001：")
c.image("17_patient_edit_dialog.png", 13.0, "图14  修改患者对话框")
c.text("保存后表格立即刷新，显示的是新体重和新手机号，操作记录里也留下了这次修改：")
c.image("18_patient_edited.png", 16.0, "图15  修改后的列表")
c.text("必填校验的实际效果——姓名空着直接点保存，只弹提示，不写库：")
c.image("32_add_validate.png", 11.0, "图16  必填字段校验")

# ================================================================ Github
c = Cursor(paras[github_idx])
c.text("代码按模块分阶段提交，从工程骨架、数据库脚本，到登录与主窗口、患者 CRUD、医生/科室/操作记录，"
       "再到调试过程中发现的缺陷修复，共 9 次提交。仓库地址：https://github.com/che147/Qt-Hospital")
c.text("提交记录（git log --oneline）：")
c.code([
    "bff5352 chore: 初始化 Qt 工程与数据库脚本",
    "7fa5d5e feat: 登录页、功能导航页与主窗口框架",
    "c017a4d feat: 患者管理页查询与增删改",
    "d691bb6 feat: 医生管理、科室管理与操作记录",
    "387bd95 fix: 修复新增患者时崩溃与操作记录列宽失效",
    "ae2a067 docs: 补充运行效果与异常场景截图",
    "64a36c7 feat: 加载 Qt 中文翻译，演示模式补充必填校验与连接失败场景",
    "b395bd9 feat: 演示模式支持 --slow 放慢节奏，补充录制脚本",
    "2cc23c0 chore: 移除误提交的录制临时帧目录，并加入忽略列表",
])
c.text("仓库已推送到 GitHub，主分支 main，README 里写了构建方法和目录说明：")
c.image("50_github_repo.png", 16.0, "图17  GitHub 仓库页面与提交记录")

# ================================================================ 测试结果
c = Cursor(paras[test_idx])
c.text("除了正常流程，重点测了数据完整性和异常分支，下面五个场景都实际操作并截图留证：")
c.text("场景一，用错误密码登录。输入 admin / 000000，程序提示“用户名或密码错误，请重新输入”，"
       "停在登录页不进入系统，同时 History 表里多了一条“登录失败：用户名 admin”的记录（图8）。", indent=True)
c.text("场景二，数据库文件缺失。把 HOSPITAL_DB 指向不存在的路径启动，程序在 main 里就弹出"
       "“数据库连接失败”并说明文件路径，随后退出，不会出现主界面能打开但一点就报错的情况（图7）。", indent=True)
c.text("场景三，必填字段缺失。新增患者时姓名留空直接保存，弹出“姓名不能为空”，对话框不关闭、数据库不新增记录；"
       "身份证少输一位同样被拦下（图16）。", indent=True)
c.text("场景四，查询无结果。输入不存在的关键字 zzz，表格清空、计数变成 0 条并给出提示，"
       "再点“显示全部”能恢复全部记录（图10）。", indent=True)
c.text("场景五，删除与修改的数据一致性。删除前先弹确认框，避免误点，确认后数据库和表格同时少一条（图11）；"
       "修改保存后立即重新查询并按 ID 定位，界面显示的体重、手机号与数据库一致，建档时间没有被覆盖（图15）。", indent=True)
c.text("测试视频按作业要求录制：连续演示登录、按姓名查询、新增一条患者、修改其体重和手机号、"
       "删除该记录并观察表格刷新，中间插入一次错误密码登录作为异常场景，最后翻到 GitHub 的提交记录。"
       "视频已录制完成，文件名 实验3-测试视频.mp4，时长约 1 分 23 秒，分辨率 1440×964，与源码一起放在“QT 实验3”目录下提交；"
       "程序内置的 --demo 演示模式就是按这条顺序自动走流程，录制时加了 --slow 放慢节奏，"
       "鼠标移动、按钮点击和逐字输入都按正常速度回放，方便看清每一步的数据变化。")

# ================================================================ 实验总结
c = Cursor(paras[summary_idx])
c.text("这次实验最大的体会是，Model/View 把“数据”和“显示”分开之后，代码量比手写 QTableWidget 少很多，"
       "但状态管理的坑并不会自动消失，反而更隐蔽。比如删除一行之后如果不重新 select，"
       "视图上看着少了一行，模型里的行号却已经错位，下一次修改就会改到别人身上；我的做法是每次提交成功都重新查询，"
       "再按主键把选中行找回来，保证界面和库始终对得上。修改时特意把 CREATEDTIMESTAMP 从旧记录里带回去，"
       "也是同一个考虑：只让用户能改的字段变，不该动的字段一个都不动。", indent=True)
c.text("调试过程中真正卡住我的是两个问题。第一个是点“添加”程序直接闪退，没有任何报错。"
       "我先在新增流程里加了日志，确认崩溃发生在对话框构造阶段，然后用 gdb 跟了一次，栈是损坏的、看不到具体帧，"
       "只能回到代码逐行看：问题出在按钮那一行——用 addButton(文字, 角色) 加的是自定义按钮，"
       "而 QDialogButtonBox::button(QDialogButtonBox::Cancel) 只对标准按钮有效，这里返回的是空指针，"
       "紧接着 setProperty 就段错误了。改成把 addButton 的返回值直接存下来再设置属性就好了。"
       "第二个问题是操作记录的时间列一直显示成“2026-11-23 ...”，改了列宽也没用，"
       "后来发现 setColumnWidth 写在 setQuery 之前，那一刻模型还是 0 列，设置被直接忽略，把列宽挪到 setQuery 之后才生效。"
       "这两个都是 AI 给的代码里看起来“没问题”的写法，只有真跑起来、点下去才会暴露。", indent=True)
c.text("AI 辅助的过程基本是：先描述现象和已经排除的可能，让它给出排查方向和候选原因，"
       "自己再回到代码里验证，最后把结论写进注释。比如崩溃那次，AI 提示了三条路——检查信号槽重复连接、"
       "检查空指针、用日志二分定位，我按第三条走通了。它给的解释不一定对，但方向经常有用；"
       "关键还是自己要看懂每一行在干什么，尤其是返回指针的接口。", indent=True)
c.text("功能上除了必做项，医生管理、科室管理和操作记录三项选做也做完了。医生表用 QSqlRelationalTableModel 关联科室，"
       "科室列自动变成下拉框，显示名称、写库写 ID，这部分几乎没写几行代码；操作记录则用 QSqlQueryModel 联表查询，"
       "每次登录、退出、增删改都写一条，出问题能顺着日志回溯操作顺序。", indent=True)
c.text("后续如果继续完善，我会把密码改成加盐哈希存储，给患者表加上分页，"
       "再把删除做成软删除，避免误删之后无法恢复。", indent=True)

doc.save(DST)
print("saved", DST)
