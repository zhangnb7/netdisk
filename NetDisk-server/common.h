#ifndef COMMON_H
#define COMMON_H
#include<QString>
////////////////////文件信息/////////////////
struct FileInfo
{

    FileInfo():fileid(0) , size(0),pFile( nullptr )
      , pos(0) , isPause(0),timestamp(0){

    }
    static QString getSize(int size) // 修正单位对应：0→B，1→KB，2→MB，3→GB
    {
        QString res;
        int count = 0;
        int tmp = size;

        // 计算单位级别：B(0)、KB(1)、MB(2)、GB(3)
        while (tmp >= 1024) {
            tmp /= 1024;
            count++;
        }

        switch (count) {
        case 0: // B
            res = QString("%1B").arg(size);
            break;
        case 1: // KB
            res = QString("%1.%2KB")
                  .arg(size / 1024)
                  .arg((int)( (size % 1024) / 1024.0 * 100 ), 2, 10, QChar('0'));
            break;
        case 2: // MB
            res = QString("%1.%2MB")
                  .arg(size / (1024*1024))
                  .arg((int)( (size % (1024*1024)) / (1024.0*1024) * 100 ), 2, 10, QChar('0'));
            break;
        case 3: // GB
            res = QString("%1.%2GB")
                  .arg(size / (1024*1024*1024))
                  .arg((int)( (size % (1024*1024*1024)) / (1024.0*1024*1024) * 100 ), 2, 10, QChar('0'));
            break;
        default:
            res = QString::number(size); // 超出GB的极端情况，直接显示原始值
            break;
        }
        return res;
    }
    int fileid;
    QString name;
    QString dir;
    QString time;
    int size;
    QString md5;
    QString type;
    QString absolutePath;

    int pos; //上传或下载到什么位置
    int timestamp;//时间戳
    int isPause; //暂停  0 1

    //文件指针
    FILE* pFile;
};


#endif // COMMON_H
