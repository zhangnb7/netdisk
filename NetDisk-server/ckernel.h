#ifndef CKERNEL_H
#define CKERNEL_H
#include "maindiallog.h"
#include <QObject>
#include "INetMediator.h"
#include "packdef.h"
#include "logindialog.h"
#include "common.h"
#include"csqlite.h"
#include <QList>
class CKernel;
typedef  void (CKernel::*PFUN)(unsigned int lSendIP , char* buf , int nlen);

class INetMediator;
#define USE_SEREER 1

class CKernel : public QObject
{
    Q_OBJECT
private:
    explicit CKernel(QObject *parent = nullptr);
    explicit CKernel(const CKernel & kernel){}
    ~CKernel(){}

    void loadIniFile();
signals:
    void SIG_updateUploadFileProgress(int timestamp,int pos);
    void SIG_updateDowloadFileProgress(int timestamp,int pos);
public:
    static CKernel* GetInstance(){
        static CKernel kernel;
        return &kernel;
    }

private slots:
    void slot_getMyShare();
    void slot_destory();
    void slot_registerCommit(QString tel,QString password,QString name);
    void slot_loginCommit(QString tel,QString password);

    void slot_uploadFile(QString path, QString dir);

    void slot_downloadFile(int fileid,QString dir);
    void slot_downloadFolder(int fileid,QString dir);
    void slot_addFolder(QString name,QString dir);
    void slot_changeDir(QString dir);
    void slot_uploadFolder(QString path,QString dir);
    //分享
    void slot_shareFile(QVector<int> fileidArray,QString dir);
    void slot_getShareByLink(int code ,QString dir);
    void slot_deleteFile(QVector<int> fileidArray, QString dir);
    void slot_setUploadPause(int timestamp, int isPause);
    void slot_setDownloadPause(int timestamp, int isPause);

    void slot_dealUploadFileRs(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealFileContentRs(unsigned int lSendIP, char *buf, int nlen);

    void slot_dealClientData(unsigned int lSendIP , char* buf , int nlen );
    void slot_dealLoginRs(unsigned int lSendIP , char* buf , int nlen );
    void slot_dealRegisterRs(unsigned int lSendIP , char* buf , int nlen );

    void slot_getCurDirFileList ();
    void slot_dealGetFileInfoRs (unsigned int lSendIP, char *buf, int nlen);

    void slot_dealFileHeaderRq(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealFileContentRq(unsigned int lSendIP, char *buf, int nlen);

    void slot_dealAddFolderRs(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealQuickUploadRs(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealShareFileRs(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealMyShareRs(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealGetShareRs(unsigned int lSendIP, char *buf, int nlen);

    void slot_dealFolderHeadRq(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealDeleteFileRs(unsigned int lSendIP, char *buf, int nlen);
    void slot_dealContinueUploadRs(unsigned int lSendIP, char *buf, int nlen);
#ifndef USE_SEREER
    void slot_dealServerData(unsigned int lSendIP , char* buf , int nlen );
#endif
private:
    void setNetPackMap();
    void SendData(char* data,int len);
    void setSystemPath();
private:
    MainDiallog * m_mainDialog;
    LoginDialog * m_loginDialog;

    QString m_ip;
    QString m_port;
    QString m_sysPath;
    QString m_curDdir;
    QString m_name;
    int m_id;
    bool m_quit;
    CSqlite * m_sql;
    INetMediator *m_tcpClient;
//    INetMediator *m_tcpServer;
    //key 时间戳 hhmmsszzz
    std::map<int,FileInfo> m_mapTimestampToFileInfo;
    PFUN m_netPackMap[_DEF_PACK_COUNT];
private:
    void InitDatabase(int id);
    void slot_writeUploadTask(FileInfo &info);
    void slot_writeDownloadTask(FileInfo &info);
    void slot_deleteUploadTask(FileInfo &info);
    void slot_deleteDownloadTask(FileInfo &info);
    void slot_getUploadTask(QList<FileInfo> &infoList);
    void slot_getDownloadTask(QList<FileInfo> &infoList);
};

#endif // CKERNEL_H
