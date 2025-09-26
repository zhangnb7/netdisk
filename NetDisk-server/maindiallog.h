#ifndef MAINDIALLOG_H
#define MAINDIALLOG_H
#include <QDialog>
#include <QCloseEvent>
#include <QMenu>
#include"common.h"
QT_BEGIN_NAMESPACE
namespace Ui { class MainDiallog; }
QT_END_NAMESPACE

class CKernel;
class MainDiallog : public QDialog
{
    Q_OBJECT

signals:
    void SIG_close();
    //文件路径|上传
    void SIG_uploadFile(QString path,QString dir);
    //文件下载
    void SIG_downloadFile(int fileid,QString dir);
    //文件夹下载
    void SIG_downloadFolder(int fileid,QString dir);
    //创建文件夹
    void SIG_addFolder(QString name,QString dir);
    //改变路径
    void SIG_changeDir(QString dir);
    //文件路径|下载
    void SIG_uploadFolder(QString path,QString dir);
    //分享
    void SIG_shareFile(QVector<int> fileidArray,QString dir);

    void SIG_getShareByLink(int code ,QString dir );
    // 删除指定目录下的一系列文件（文件ID通过数组传递）
    void SIG_deleteFile(QVector<int> fileidArray, QString dir);
    // 设置上传暂停：timestamp 标识文件，isPause=1 暂停 / 0 开始
    void SIG_setUploadPause(int timestamp, int isPause);
    // 设置下载暂停
    void SIG_setDownloadPause(int timestamp, int isPause);
public:
    MainDiallog(QWidget *parent = nullptr);
    ~MainDiallog();

    void closeEvent(QCloseEvent * event);
private slots:
    void slot_setInfo(QString name);

    void on_pb_file_clicked();

    void on_pb_cs_clicked();

    void on_pb_fx_clicked();

    void on_pb_newfile_clicked();

    bool slot_getFileInfoByTimestamp(int timestamp,FileInfo &info);

    bool slot_getUploadFileInfoByTimestamp(int timestamp,FileInfo &info);

    void slot_addFile(bool flag);

    void slot_uploadFile(bool flag);

    void slot_uploadFolder(bool flag);

    void slot_downloadFile(bool flag);

    void slot_shareFile(bool flag);

    void slot_deleteFile(bool flag);

    void slot_openPath(bool flag);

    void slot_getShare(bool flag);

    void slot_uploadPause(bool flag);

    void slot_uploadResume(bool flag);

    void slot_downloadPause(bool flag);

    void slot_downloadResume(bool flag);



    void slot_insertUploadFile(FileInfo &info);

    void slot_insertUploadComplete(FileInfo &info);

    void slot_insertDownloadComplete(FileInfo &info);

    void slot_insertFileInfo (FileInfo &info);

    void slot_insertDownloadFile(FileInfo &info);

    void slot_updateUploadFileProgress(int timestamp, int pos);

    void on_table_file_cellClicked(int row, int column);

    void slot_updateDownloadFileProgress(int timestamp, int pos);

    void slot_deleteDownloadFileByRow(int row);

    void slot_deleteUploadFileByRow(int row);

    void on_table_file_customContextMenuRequested(const QPoint &pos);

    void slot_deleteAllFileInfo();

    void on_table_file_cellDoubleClicked(int row, int column);

    void on_pb_left_clicked();

    void slot_insertShareFileInfo(QString name, int size, QString time, int shareLink);

    void slot_deleteAllShareInfo();

    void on_table_sc_cellClicked(int row, int column);

    void on_table_xz_cellClicked(int row, int column);

    void on_table_wc_cellClicked(int row, int column);

private:
    Ui::MainDiallog *ui;
    QMenu m_menuAddFile;
    QMenu m_menuFileInfo;
    QMenu m_menuUpload;
    QMenu m_menuDownload;
    friend class CKernel;
};
#endif // MAINDIALLOG_H
