QT += core gui charts

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET = async_sync_controller
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    async_controller.cpp

HEADERS += \
    mainwindow.h \
    async_controller.h

DISTFILES += \
    .gitignore
