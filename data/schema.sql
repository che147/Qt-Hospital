-- =============================================================
--  Qt 应用程序开发 实验三  医院诊疗系统 数据库建表脚本
--  数据库：SQLite 3        文件：data/hospital.db
-- =============================================================
PRAGMA foreign_keys = ON;

DROP TABLE IF EXISTS History;
DROP TABLE IF EXISTS Doctor;
DROP TABLE IF EXISTS Department;
DROP TABLE IF EXISTS Patient;
DROP TABLE IF EXISTS "User";

-- 1. 用户表：登录校验
CREATE TABLE "User" (
    ID        VARCHAR(10) NOT NULL PRIMARY KEY,
    FULLNAME  VARCHAR(50) NOT NULL,
    USERNAME  VARCHAR(30) NOT NULL UNIQUE,
    PASSWORD  VARCHAR(64) NOT NULL,
    ROLE      VARCHAR(20) DEFAULT 'admin'
);

-- 2. 科室表
CREATE TABLE Department (
    ID    VARCHAR(10) NOT NULL PRIMARY KEY,
    NAME  VARCHAR(50) NOT NULL UNIQUE
);

-- 3. 医生表（外键指向科室）
CREATE TABLE Doctor (
    ID             VARCHAR(10) NOT NULL PRIMARY KEY,
    EMPLOYEE_NO    VARCHAR(20) NOT NULL UNIQUE,
    NAME           VARCHAR(50) NOT NULL,
    TITLE          VARCHAR(20),
    DEPARTMENT_ID  VARCHAR(10),
    FOREIGN KEY (DEPARTMENT_ID) REFERENCES Department(ID)
);

-- 4. 患者表
CREATE TABLE Patient (
    ID                VARCHAR(32) NOT NULL PRIMARY KEY,
    ID_CARD           VARCHAR(18) NOT NULL UNIQUE,
    NAME              VARCHAR(50) NOT NULL,
    SEX               INTEGER     NOT NULL DEFAULT 0,
    DOB               DATE,
    HEIGHT            REAL,
    WEIGHT            REAL,
    MOBILEPHONE       VARCHAR(11),
    AGE               INTEGER,
    CREATEDTIMESTAMP  DATETIME DEFAULT CURRENT_TIMESTAMP
);

-- 5. 操作记录表（外键指向用户）
CREATE TABLE History (
    ID         INTEGER      PRIMARY KEY AUTOINCREMENT,
    USER_ID    VARCHAR(10),
    EVENT      VARCHAR(200) NOT NULL,
    TIMESTAMP  DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (USER_ID) REFERENCES "User"(ID)
);

CREATE INDEX idx_patient_name   ON Patient(NAME);
CREATE INDEX idx_patient_idcard ON Patient(ID_CARD);
CREATE INDEX idx_history_time   ON History(TIMESTAMP);

-- ============================ 初始数据 ============================
INSERT INTO "User" (ID, FULLNAME, USERNAME, PASSWORD, ROLE) VALUES
 ('U001', '翁丞贤', 'admin', '123456', 'admin'),
 ('U002', '门诊护士', 'nurse', '123456', 'user');

INSERT INTO Department (ID, NAME) VALUES
 ('D01', '内科'), ('D02', '外科'), ('D03', '儿科'), ('D04', '骨科');

INSERT INTO Doctor (ID, EMPLOYEE_NO, NAME, TITLE, DEPARTMENT_ID) VALUES
 ('DOC001', '2023001', '张伟', '主任医师', 'D01'),
 ('DOC002', '2023002', '李娜', '主治医师', 'D02'),
 ('DOC003', '2023003', '王强', '副主任医师', 'D03'),
 ('DOC004', '2023004', '赵敏', '住院医师', 'D04');

INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES
 ('P2026001', '441900199803125678', '陈晓东', 1, '1998-03-12', 175.5, 68.0, '13800138001', 28, '2026-11-20 09:15:00'),
 ('P2026002', '441900200111054321', '林小雨', 0, '2001-11-05', 162.0, 50.5, '13800138002', 25, '2026-11-20 10:02:00'),
 ('P2026003', '441900198507219876', '黄志强', 1, '1985-07-21', 170.0, 75.2, '13800138003', 41, '2026-11-21 14:30:00'),
 ('P2026004', '441900201503188765', '周乐乐', 0, '2015-03-18', 130.0, 28.4, '13800138004', 11, '2026-11-22 08:40:00'),
 ('P2026005', '441900197712301234', '吴美玲', 0, '1977-12-30', 158.5, 56.8, '13800138005', 48, '2026-11-22 16:05:00');

INSERT INTO History (USER_ID, EVENT, TIMESTAMP) VALUES
 ('U001', '系统初始化：创建数据库与初始数据', '2026-11-23 20:10:00');
