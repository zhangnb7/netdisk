#ifndef MYTABLEWIDGETITEM_H
#define MYTABLEWIDGETITEM_H

#include<QTableWidgetItem>
#include"common.h"

class MainDiallog;
class MyTableWidgetItem:public QTableWidgetItem{
public:
    MyTableWidgetItem();
public slots:
    void siot_setInfo(FileInfo & info);
private:
    FileInfo m_info;
    friend class MainDiallog;


};
#endif // MYTABLEWIDGETITEM_H
