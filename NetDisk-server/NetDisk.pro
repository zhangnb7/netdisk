QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0
include(./netapi/netapi.pri)
INCLUDEPATH += ./netapi/

include(./md5/md5.pri)
INCLUDEPATH +=./md5/

include(./sqlapi/sqlapi.pri)
INCLUDEPATH += ./sqlapi/

SOURCES += \
    ckernel.cpp \
    logindialog.cpp \
    main.cpp \
    maindiallog.cpp \
    mytablewidgetitem.cpp

HEADERS += \
    ckernel.h \
    common.h \
    logindialog.h \
    maindiallog.h \
    mytablewidgetitem.h

FORMS += \
    logindialog.ui \
    maindiallog.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resource.qrc

DISTFILES += \
    face/btn_avatar_a0.png \
    face/btn_avatar_a1.png \
    face/btn_avatar_a10.png \
    face/btn_avatar_a100.png \
    face/btn_avatar_a101.png \
    face/btn_avatar_a102.png \
    face/btn_avatar_a103.png \
    face/btn_avatar_a104.png \
    face/btn_avatar_a105.png \
    face/btn_avatar_a11.png \
    face/btn_avatar_a12.png \
    face/btn_avatar_a13.png \
    face/btn_avatar_a14.png \
    face/btn_avatar_a15.png \
    face/btn_avatar_a16.png \
    face/btn_avatar_a17.png \
    face/btn_avatar_a18.png \
    face/btn_avatar_a19.png \
    face/btn_avatar_a2.png \
    face/btn_avatar_a20.png \
    face/btn_avatar_a21.png \
    face/btn_avatar_a22.png \
    face/btn_avatar_a23.png \
    face/btn_avatar_a24.png \
    face/btn_avatar_a25.png \
    face/btn_avatar_a26.png \
    face/btn_avatar_a27.png \
    face/btn_avatar_a28.png \
    face/btn_avatar_a29.png \
    face/btn_avatar_a3.png \
    face/btn_avatar_a30.png \
    face/btn_avatar_a31.png \
    face/btn_avatar_a32.png \
    face/btn_avatar_a33.png \
    face/btn_avatar_a34.png \
    face/btn_avatar_a35.png \
    face/btn_avatar_a36.png \
    face/btn_avatar_a37.png \
    face/btn_avatar_a38.png \
    face/btn_avatar_a39.png \
    face/btn_avatar_a4.png \
    face/btn_avatar_a40.png \
    face/btn_avatar_a41.png \
    face/btn_avatar_a42.png \
    face/btn_avatar_a43.png \
    face/btn_avatar_a44.png \
    face/btn_avatar_a45.png \
    face/btn_avatar_a46.png \
    face/btn_avatar_a47.png \
    face/btn_avatar_a48.png \
    face/btn_avatar_a49.png \
    face/btn_avatar_a5.png \
    face/btn_avatar_a50.png \
    face/btn_avatar_a51.png \
    face/btn_avatar_a52.png \
    face/btn_avatar_a53.png \
    face/btn_avatar_a54.png \
    face/btn_avatar_a55.png \
    face/btn_avatar_a56.png \
    face/btn_avatar_a57.png \
    face/btn_avatar_a58.png \
    face/btn_avatar_a59.png \
    face/btn_avatar_a6.png \
    face/btn_avatar_a60.png \
    face/btn_avatar_a61.png \
    face/btn_avatar_a62.png \
    face/btn_avatar_a63.png \
    face/btn_avatar_a64.png \
    face/btn_avatar_a65.png \
    face/btn_avatar_a66.png \
    face/btn_avatar_a67.png \
    face/btn_avatar_a68.png \
    face/btn_avatar_a69.png \
    face/btn_avatar_a7.png \
    face/btn_avatar_a70.png \
    face/btn_avatar_a71.png \
    face/btn_avatar_a72.png \
    face/btn_avatar_a73.png \
    face/btn_avatar_a74.png \
    face/btn_avatar_a75.png \
    face/btn_avatar_a76.png \
    face/btn_avatar_a77.PNG \
    face/btn_avatar_a78.PNG \
    face/btn_avatar_a79.PNG \
    face/btn_avatar_a8.png \
    face/btn_avatar_a80.png \
    face/btn_avatar_a81.png \
    face/btn_avatar_a82.png \
    face/btn_avatar_a83.png \
    face/btn_avatar_a84.png \
    face/btn_avatar_a85.png \
    face/btn_avatar_a86.png \
    face/btn_avatar_a87.png \
    face/btn_avatar_a88.png \
    face/btn_avatar_a89.png \
    face/btn_avatar_a9.png \
    face/btn_avatar_a90.png \
    face/btn_avatar_a91.png \
    face/btn_avatar_a92.png \
    face/btn_avatar_a93.png \
    face/btn_avatar_a94.png \
    face/btn_avatar_a95.png \
    face/btn_avatar_a96.png \
    face/btn_avatar_a97.png \
    face/btn_avatar_a98.png \
    face/btn_avatar_a99.png \
    images/Cancel_32x32.png \
    images/CheckBox_32x32.png \
    images/addFile.png \
    images/check.png \
    images/delete.png \
    images/file.png \
    images/folder.png \
    images/logo.ico \
    images/pause.png \
    images/play.png \
    images/search.png \
    images/share.png \
    images/transmit.ico \
    tb/aqy.png \
    tb/baidu.png \
    tb/baike.png \
    tb/caipiao.png \
    tb/doudizhu.png \
    tb/fenghuang.png \
    tb/guoke.png \
    tb/hao123.png \
    tb/hdcp.png \
    tb/hqjs.png \
    tb/icon58.png \
    tb/login_input_bg.9.png \
    tb/m1905.png \
    tb/manhua.png \
    tb/mblog2.png \
    tb/mimi.png \
    tb/mmb.png \
    tb/mop.png \
    tb/music.png \
    tb/myw.png \
    tb/net163.png \
    tb/picnews.png \
    tb/py.png \
    tb/qq.png \
    tb/qzone.png \
    tb/rdsp.png \
    tb/renren.png \
    tb/shareyd.png \
    tb/sinamb.png \
    tb/souhu.png \
    tb/sports3g.png \
    tb/taobao.png \
    tb/tclt.png \
    tb/tengxun.png \
    tb/tenpic.png \
    tb/tenword.png \
    tb/tieba.png \
    tb/train.png \
    tb/ty.png \
    tb/wenyis.png \
    tb/xh2.png \
    tb/xinlang.png \
    tb/ycdt.png \
    tb/ycts.png \
    tb/youyuan.png \
    tb/ysxs.png \
    tb/zhihu.png \
    tb/zhzw.png
