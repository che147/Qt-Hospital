QT       += core gui sql widgets
CONFIG   += c++17

TEMPLATE  = app
TARGET    = HospitalApp

# 医院诊疗系统 —— Qt 应用程序开发 实验三
SOURCES += \
    main.cpp \
    dbmanager.cpp \
    mainwindow.cpp \
    loginpage.cpp \
    welcomepage.cpp \
    patientpage.cpp \
    patientdialog.cpp \
    doctorpage.cpp \
    departmentpage.cpp \
    historypage.cpp \
    delegates.cpp \
    demo.cpp

HEADERS += \
    dbmanager.h \
    mainwindow.h \
    loginpage.h \
    welcomepage.h \
    patientpage.h \
    patientdialog.h \
    doctorpage.h \
    departmentpage.h \
    historypage.h \
    delegates.h \
    demo.h

INCLUDEPATH += .
