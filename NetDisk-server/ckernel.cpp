#include "ckernel.h"
#include<QDebug>
#include"TcpClientMediator.h"
#include"TcpServerMediator.h"
#include<QMessageBox>
#include <QCoreApplication>
#include <QFileInfo>
#include <QSettings>
#include<QTextCodec>
#include<QFileInfo>
#include<QDateTime>
#include<QDir>
#include<QThread>
#include"md5.h"
#define NetMap(a) m_netPackMap[a-_DEF_PACK_BASE]
CKernel::CKernel(QObject *parent) : QObject(parent),m_id(0),m_quit(false)
{
    //协议映射
    setNetPackMap();
    //配置文件
    loadIniFile();
    //设置默认路径
    setSystemPath();
    m_tcpClient=new TcpClientMediator;
    connect(m_tcpClient,SIGNAL(SIG_ReadyData(uint,char*,int)),this,SLOT(slot_dealClientData(uint,char*,int)));

    m_tcpClient->OpenNet(m_ip.toStdString().c_str(),m_port.toInt());
    m_loginDialog =new LoginDialog;

    connect(m_loginDialog,SIGNAL(SIG_registerCommit(QString,QString,QString)),this,SLOT(slot_registerCommit(QString,QString,QString)));
    connect(m_loginDialog,SIGNAL(SIG_loginCommit(QString,QString)),this,SLOT(slot_loginCommit(QString,QString)));
    m_loginDialog->show();
    m_mainDialog =new MainDiallog;
    m_mainDialog->show();
    connect(m_mainDialog,SIGNAL(SIG_close()),this,SLOT(slot_destory()));
    connect(m_mainDialog,SIGNAL(SIG_uploadFile(QString,QString)),this,SLOT(slot_uploadFile(QString,QString)));
    connect(this, SIGNAL(SIG_updateUploadFileProgress(int, int)), m_mainDialog, SLOT(slot_updateUploadFileProgress(int, int)));
    connect( m_mainDialog , SIGNAL(SIG_downloadFile(int,QString)) , this ,SLOT(slot_downloadFile(int,QString)) );
    connect( m_mainDialog , SIGNAL(SIG_downloadFolder(int,QString)) , this ,SLOT(slot_downloadFolder(int,QString)) );
    connect( this ,SIGNAL(SIG_updateDowloadFileProgress(int,int)) ,m_mainDialog , SLOT(slot_updateDownloadFileProgress(int,int)) );
    connect( m_mainDialog , SIGNAL(SIG_addFolder(QString,QString)) ,this , SLOT(slot_addFolder(QString,QString)) );
    connect(m_mainDialog, SIGNAL(SIG_changeDir(QString)), this, SLOT(slot_changeDir(QString)));
    connect( m_mainDialog , SIGNAL( SIG_uploadFolder(QString,QString)) , this , SLOT( slot_uploadFolder(QString,QString)) );
    connect( m_mainDialog , SIGNAL( SIG_shareFile(QVector<int> ,QString )) , this , SLOT( slot_shareFile(QVector<int> ,QString )) );
    connect( m_mainDialog, SIGNAL(SIG_getShareByLink(int,QString)), this, SLOT(slot_getShareByLink(int,QString)) );
    connect( m_mainDialog, SIGNAL(SIG_deleteFile(QVector<int>, QString)), this, SLOT(slot_deleteFile(QVector<int>, QString)) );
    connect( m_mainDialog, SIGNAL(SIG_setUploadPause(int , int)), this, SLOT(slot_setUploadPause(int , int)) );
    connect( m_mainDialog, SIGNAL(SIG_setDownloadPause(int , int)), this, SLOT(slot_setDownloadPause(int , int )) );


}
//生成md5
#define MD5_KEy "1234"
std::string getMD5(QString val){
    QString str=QString("%1_%2").arg(val).arg(MD5_KEy);
    MD5 md(str.toStdString());
    qDebug()<<str<<"md5"<<md.toString().c_str();
    return md.toString();
}
// QString -> char* gb2312
void Utf8ToGB2312( char* gbbuf , int nlen ,QString& utf8)
{
    //转码的对象
    QTextCodec * gb2312code = QTextCodec::codecForName( "gb2312");
    //QByteArray char 类型数组的封装类 里面有很多关于转码 和 写IO的操作
    QByteArray ba = gb2312code->fromUnicode( utf8 );// Unicode -> 转码对象的字符集

    strcpy_s ( gbbuf , nlen , ba.data() );
}

void CKernel::slot_getMyShare()
{
    STRU_MY_SHARE_RQ rq;
    rq.userid = m_id;

    SendData( (char*)&rq, sizeof(rq) );
}
//获取文件md5
static std::string getFileMD5( QString path)
{
    //打开文件，读取文件内容，读到md5类 ，生成md5
    FILE* pFile = nullptr;
    //fopen 如果有中文 支持ANSI 编码 使用ascii码
    //path 里面是 utf8( qt默认的 )编码
    char buf[1000] = "";
    Utf8ToGB2312( buf , 1000 , path );
    pFile = fopen( buf , "rb" ); //二进制只读
    if( !pFile ){
        qDebug() << "file md5 open fail";
        return string();
    }
    int len = 0;

    MD5 md;
    do{
        //缓冲区 ，一次读多少 ，读多少次 ，文件指针 返回值读成功次数
        len = fread( buf , 1 , 1000 , pFile );
        md.update( buf , len );

        //为了避免阻塞窗口线程，影响事件循环 ，加入下面的处理 将信号取出并执行
        QCoreApplication::processEvents( QEventLoop::AllEvents , 100 );
    }while( len > 0 );
    fclose( pFile );

    qDebug() << "file md5:" << md.toString().c_str();

    return md.toString();
}

void CKernel::loadIniFile()
{
    //默认值
    m_ip="126.130.4.12";
    m_port="8004";
    //获取目录
    QString path=QCoreApplication::applicationDirPath()+"/config.ini";
    //查看目录是否存在,不存在写入默认值
    QFileInfo info(path);
    if(info.exists()){
        //打开
        QSettings setting(path,QSettings::IniFormat);
        setting.beginGroup("net");
        QVariant strIp=setting.value("ip","");
        QVariant strPort=setting.value("port","");
        //赋值
        if(!strIp.toString().isEmpty()) m_ip=strIp.toString();
        if(!strPort.toString().isEmpty()) m_port=strPort.toString();
        //关闭组
        setting.endGroup();

    }else{
        //查看这个路径文件，没有创建
        QSettings setting(path,QSettings::IniFormat);
        //打开
        setting.beginGroup("net");
        //设置key value
        setting.setValue("ip",m_ip);
        setting.setValue("port",m_port);
        //关闭组
        setting.endGroup();
    }
    qDebug()<<"ip:"<<m_ip<<"port:"<<m_port;

}

void CKernel::slot_destory(){
    qDebug()<<__func__;
    m_quit=true;
    m_tcpClient->CloseNet();
    delete m_tcpClient;

    delete m_loginDialog;
    delete m_mainDialog;
}

void CKernel::slot_registerCommit(QString tel, QString password, QString name)
{
    STRU_REGISTER_RQ rq;
    strcpy(rq.tel,tel.toStdString().c_str());
//    strcpy(rq.password,password.toStdString().c_str());
    strcpy(rq.password,getMD5(password).c_str());
    std::string strName=name.toStdString();
    strcpy(rq.name,strName.c_str());

    SendData((char*)&rq,sizeof(rq));
}

void CKernel::slot_loginCommit(QString tel, QString password)
{
    STRU_LOGIN_RQ rq;
    strcpy(rq.tel,tel.toStdString().c_str());
//    strcpy(rq.password,password.toStdString().c_str());
    strcpy(rq.password,getMD5(password).c_str());

    SendData((char*)&rq,sizeof(rq));
}

void CKernel::slot_uploadFile(QString path, QString dir)
{
    qDebug()<<__func__;
    QFileInfo qFileInfo(path);

        //文件信息存储
        FileInfo info;
        info.absolutePath = path;
        info.dir = dir;
        info.md5 = QString::fromStdString( getFileMD5(path) );
        info.name = qFileInfo.fileName() ;
        info.size = qFileInfo.size() ; // fopen fseek ftell
        info.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
        info.type = "file";

        char buf[1000]="";
        Utf8ToGB2312( buf , 1000 , path );
        info.pFile =  fopen( buf , "rb");
        if( !info.pFile ){
            qDebug()<<"file open fail";
            return;
        }

        int timestamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();
        //检测时间戳重复
        while(m_mapTimestampToFileInfo.count(timestamp)>0){
            timestamp++;
        }
        info.timestamp=timestamp;
        qDebug() << "timestamp:"<< timestamp ;

        //存储到map里面 key 时间戳 value 文件信息
        m_mapTimestampToFileInfo[ timestamp ] = info;

        //发上传文件请求
        STRU_UPLOAD_FILE_RQ rq;
        //兼容中文
        std::string strDir = dir.toStdString();
        strcpy_s( rq.dir , strDir.c_str() );
        //兼容中文
        std::string strName = info.name.toStdString();
        strcpy_s( rq.fileName , strName.c_str() );

        std::string filetype="file";
        strcpy_s( rq.fileType , filetype.c_str() ) ;
        strcpy_s( rq.md5 , info.md5.toStdString().c_str() ) ;

        rq.size = info.size;
        strcpy_s( rq.time , info.time.toStdString().c_str() ) ;
        rq.timestamp = timestamp;
        rq.userid =  m_id;

        SendData( (char*)&rq , sizeof(rq) );
}

void CKernel::slot_downloadFile(int fileid, QString dir)
{
    qDebug()<<__func__;
    //请求
    STRU_DOWNLOAD_FILE_RQ rq;
    //中文
    std::string strDir = dir.toStdString();
    strcpy_s(rq.dir, strDir.c_str());
    rq.fileid = fileid;
    int timestamp= QDateTime::currentDateTime().toString("hhmmsszzz").toInt();

    while(m_mapTimestampToFileInfo.count(timestamp)>0){
        timestamp++;
    }
    rq.timestamp =timestamp;
    rq.userid = m_id;

    SendData((char*)&rq, sizeof(rq));
}

void CKernel::slot_downloadFolder(int fileid, QString dir)
{
    STRU_DOWNLOAD_FOLDER_RQ rq;

    string strDir = dir.toStdString();

    strcpy_s(rq.dir, strDir.c_str());

    rq.fileid = fileid;

    int timestamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();
    while (m_mapTimestampToFileInfo.count(timestamp) > 0) {
        timestamp++;
    }
    rq.timestamp = timestamp;
    rq.userid = m_id;

    SendData((char*)&rq, sizeof(rq));
}

void CKernel::slot_getCurDirFileList ()
{
    qDebug()<< __func__;
// 向服务器发送获取当前目录文件列表
STRU_GET_FILE_INFO_RQ rq;
rq.userid = m_id;
// 兼容中文
std::string strDir = m_curDdir.toStdString ();
strcpy_s (rq.dir , strDir.c_str () );
SendData ( (char*)&rq , sizeof (rq) );
}

void CKernel::slot_addFolder(QString name, QString dir)
{
       //发请求包
       STRU_ADD_FOLDER_RQ rq;

       string strDir = dir.toStdString();
       strcpy_s( rq.dir , strDir.c_str() );

       string strName = name.toStdString();
       strcpy_s(rq.fileName , strName.c_str() );

       string strTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss").toStdString();
       strcpy_s( rq.time , strTime.c_str() );

       rq.timestamp = QDateTime::currentDateTime().toString("hhmmsszzz").toInt();

       rq.userid = m_id;

       SendData( (char*)&rq , sizeof(rq) );
}

void CKernel::slot_changeDir(QString dir)
{
        //更新当前的目录
        m_curDdir = dir;
        //刷新列表
        m_mainDialog->slot_deleteAllFileInfo();
        slot_getCurDirFileList();
}

void CKernel::slot_uploadFolder(QString path, QString dir)
{
    qDebug()<<__func__;
        QFileInfo info( path ); // 用于获取文件名字
        QDir dr(path);
        //当前文件夹的处理 addFolder c:/项目  下面 是有 /0314/  /0527/  1.txt 上传到/05/
        //qDebug() <<"folder:" << info.fileName() <<" dir:" << dir;
        slot_addFolder( info.fileName() , dir  );
        //获取文件夹下面一层 所有文件的路径(文件信息)
        QFileInfoList lst = dr.entryInfoList( ); //获取路径下所有文件的文件信息列表
        // 遍历所有文件
        QString newDir = dir + info.fileName() + "/";
        for( int i = 0 ; i < lst.size() ; ++i )
        {
            QFileInfo file = lst.at( i );
            //如果是 . 继续
            if(  file.fileName() == "." ) continue;
            //如果是 .. 继续
            if(  file.fileName() == ".." ) continue;
            //如果是文件 uploadFile  ->  路径 文件信息的绝对路径  传到什么目录 /05/项目
            if(  file.isFile() )
                //qDebug() <<"file:" << file.absoluteFilePath() <<" dir:" << newDir;
                slot_uploadFile( file.absoluteFilePath(), newDir); // 1.txt -> /05/项目
            //如果是文件夹 slot_uploadFolder 递归
            if(  file.isDir() )
                slot_uploadFolder( file.absoluteFilePath() , newDir  );
        }
}

void CKernel::slot_shareFile(QVector<int> fileidArray, QString dir)
{
    //打包
        int packlen = sizeof(STRU_SHARE_FILE_RQ) + sizeof(int) * fileidArray.size();

        STRU_SHARE_FILE_RQ *rq = (STRU_SHARE_FILE_RQ *)malloc(packlen);
        rq->init();
        rq->itemCount = fileidArray.size();
        for (int i = 0; i < fileidArray.size(); ++i) {
            rq->fileidArray[i] = fileidArray[i];
        }
        rq->userid = m_id;
        std::string strDir = dir.toStdString();
        strcpy(rq->dir, strDir.c_str());
        QString time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
        strcpy(rq->shareTime, time.toStdString().c_str());

        SendData((char *)rq, packlen);
        free(rq);
}

void CKernel::slot_getShareByLink(int code, QString dir)
{
    // 发请求
    STRU_GET_SHARE_RQ rq;
    string tmpDir = dir.toStdString();
    strcpy( rq.dir, tmpDir.c_str() );
    rq.shareLink = code;

    string time = QDateTime::currentDateTime()
                    .toString("yyyy-MM-dd hh:mm:ss")
                    .toStdString();
    strcpy( rq.time, time.c_str() );

    rq.userid = m_id;

    SendData( (char*)&rq, sizeof(rq) );
}

void CKernel::slot_deleteFile(QVector<int> fileidArray, QString dir)
{
    // 1. 计算数据包长度：基础结构体大小 + 文件ID数组的总字节数
    int packlen = sizeof(STRU_DELETE_FILE_RQ) +
                  fileidArray.size() * sizeof(int);

    // 2. 分配内存，构造删除请求结构体
    STRU_DELETE_FILE_RQ *rq =
        (STRU_DELETE_FILE_RQ *)malloc(packlen);
    rq->init();  // 初始化结构体（需确认 init() 功能，如清零或默认值）

    // 3. 填充目录路径（需注意 strcpy 不安全，有溢出风险）
    string strDir = dir.toStdString();
    strcpy(rq->dir, strDir.c_str());

    // 4. 填充文件数量、用户ID
    rq->fileCount = fileidArray.size();
    rq->userid = m_id;  // m_id 需是已定义的用户ID成员

    // 5. 填充文件ID数组
    for (int i = 0; i < rq->fileCount; ++i) {
        rq->fileidArray[i] = fileidArray[i];
    }

    // 6. 发送删除请求（需确认 SendData 功能，如网络发送或进程通信）
    SendData((char*)rq, packlen);

    // 7. 释放内存（避免内存泄漏）
    free(rq);
}

void CKernel::slot_setUploadPause(int timestamp, int isPause)
{
    // isPause 1 从正在上传变为暂停  isPause 0 从暂停 变为开始继续上传
    // 需要找到文件信息结构体
    // map里面有 程序未退的情况 直接置位
    // map中没有 证明程序退出的 断点续传 需要走协议
    if (m_mapTimestampToFileInfo.count(timestamp) > 0) {
        m_mapTimestampToFileInfo[timestamp].isPause = isPause;
    } else {
        // 断点续传 todo
        // 创建fileinfo 然后打开文件 放到map里面
        FileInfo info ;
        bool res= m_mainDialog->slot_getUploadFileInfoByTimestamp(timestamp,info);
        if(!res){
            return;
        }
        // 转化 路径转成ASCII
        char pathbuf[1000] = "";
        Utf8ToGB2312(pathbuf, 1000, info.absolutePath);
        // 打开文件 二进制只读
        info.pFile = fopen(pathbuf, "rb");
        // 打开文件 如果文件无法打开，就退出
        if (!info.pFile) {
            qDebug() << "打开失败" << info.absolutePath;
            return;
        }
        info.isPause = 0;  // 避免开始 就停在循环那里

        m_mapTimestampToFileInfo[timestamp] = info;

        // 发送上传续传请求
        STRU_CONTINUE_UPLOAD_RQ rq;
        string strDir = info.dir.toStdString();
        strcpy(rq.dir, strDir.c_str());
        rq.fileid = info.fileid;
        rq.timestamp = timestamp;
        rq.userid = m_id;
        SendData((char*)&rq, sizeof(rq));
    }
}

void CKernel::slot_setDownloadPause(int timestamp, int isPause)
{
    // isPause 1 从正在下载变为暂停  isPause 0 从暂停 变为开始继续下载
    // 需要找到文件信息结构体
    // map里面有 程序未退的情况 直接置位
    if (m_mapTimestampToFileInfo.count(timestamp) > 0) {
        m_mapTimestampToFileInfo[timestamp].isPause = isPause;
    } else {
        // 断点续传 todo
        // 下载的信息存到数据库，重新登录加载，然后点击开始(继续)
        if (isPause == 0) {
            // 断点续传
            // 1.创建信息结构体 装到map里面
            // 信息 在哪里？ 可以直接从空间里面取出
            FileInfo info ;
            bool res= m_mainDialog->slot_getFileInfoByTimestamp(timestamp,info);
            if(!res){
                return;
            }
            // 转化 路径转成ASCII
            char pathbuf[1000] = "";
            Utf8ToGB2312(pathbuf, 1000, info.absolutePath);
            // 打开文件 二进制追加 不能是w 因为 会清空
            info.pFile = fopen(pathbuf, "ab");

            if (!info.pFile) {
                qDebug() << "打开失败" << info.absolutePath;
                return;
            }
            info.isPause = 0;  // 避免开始 就停在循环那里

            m_mapTimestampToFileInfo[timestamp] = info;

            // 2.发协议 告诉服务器 文件下载到哪里了，然后服务器跳转到哪里 ,从那开始继续读，然后文件块发送
            // 服务器接收 有两种可能 1. 文件信息还在（客户端出现异常很快好了，没有超过预订删除客户端所有信息的时间 ）2. 不在（超过了时间 ）
            STRU_CONTINUE_DOWNLOAD_RQ rq;
            rq.fileid = info.fileid;
            string dirstr = info.dir.toStdString();
            strcpy(rq.dir, dirstr.c_str());
            rq.pos = info.pos;
            rq.timestamp = info.timestamp;
            rq.userid = m_id;
            SendData((char*)&rq, sizeof(rq));
        }
    }
}


void CKernel::setNetPackMap()
{
    memset(m_netPackMap,0,sizeof(PFUN)*_DEF_PACK_COUNT);

    NetMap(_DEF_PACK_LOGIN_RS)=&CKernel::slot_dealLoginRs;
    NetMap(_DEF_PACK_REGISTER_RS)=&CKernel::slot_dealRegisterRs;
    NetMap(_DEF_PACK_UPLOAD_FILE_RS)=&CKernel::slot_dealUploadFileRs;
    NetMap(_DEF_PACK_FILE_CONTENT_RS)=&CKernel::slot_dealFileContentRs;
    NetMap(_DEF_PACK_GET_FILE_INFO_RS)=&CKernel::slot_dealGetFileInfoRs;
    NetMap(_DEF_PACK_FILE_HEADER_RQ)=&CKernel::slot_dealFileHeaderRq;
    NetMap(_DEF_PACK_FILE_CONTENT_RQ)=&CKernel::slot_dealFileContentRq;
    NetMap(_DEF_PACK_ADD_FOLDER_RS)=&CKernel::slot_dealAddFolderRs;
    NetMap(_DEF_PACK_QUICK_UPLOAD_RS)=&CKernel::slot_dealQuickUploadRs;
    NetMap(_DEF_PACK_SHARE_FILE_RS)=&CKernel::slot_dealShareFileRs;
    NetMap(_DEF_PACK_MY_SHARE_RS)=&CKernel::slot_dealMyShareRs;
    NetMap( _DEF_PACK_GET_SHARE_RS ) = &CKernel::slot_dealGetShareRs;
    NetMap( _DEF_PACK_FOLDER_HEADER_RQ ) = &CKernel::slot_dealFolderHeadRq;
    NetMap( _DEF_PACK_DELETE_FILE_RS ) = &CKernel::slot_dealDeleteFileRs;
    NetMap( _DEF_PACK_CONTINUE_UPLOAD_RS ) = &CKernel::slot_dealContinueUploadRs;



}

void CKernel::SendData(char *data, int len)
{
    m_tcpClient->SendData(0,data,len);
}

void CKernel::setSystemPath()
{
    // 系统路径组成 ： exe 同级  ./NetDisk
    QString path = QCoreApplication::applicationDirPath() + "/NetDisk";

    QDir dir;
    // 没有文件夹  创建
    if (!dir.exists(path)) {
        dir.mkdir(path);  // 只能创建一层
    }
    m_sysPath = path;
}

void CKernel::slot_dealClientData(unsigned int lSendIP, char *buf, int nlen)
{
//    QString str=QString("来自服务端：%1").arg(QString::fromStdString(buf));
//    QMessageBox::about(NULL,"提示",str);
    int type=*(int*)buf;
    qDebug()<<__func__;

    if(type>=_DEF_PACK_BASE && type<_DEF_PACK_BASE+_DEF_PACK_COUNT){
        PFUN pf=NetMap(type);
        if(pf){
            (this->*pf)(lSendIP, buf,  nlen);
        }
    }
    delete [] buf;
}

void CKernel::slot_dealLoginRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<< __func__;
    //拆包
    STRU_LOGIN_RS * rs = (STRU_LOGIN_RS *)buf;

    //根据不同结果 显示
    switch( rs->result ){
    case user_not_exist:
        QMessageBox::about( m_loginDialog , "提示", "手机号不存在，登录失败" );
        break;
    case password_error:
        QMessageBox::about( m_loginDialog , "提示", "密码错误，登录失败" );
        break;
    case login_success:
        //前台
        m_loginDialog ->hide();
        m_mainDialog->show();
        //后台
        m_name = rs->name;
        m_id = rs->userid;

        m_mainDialog->slot_setInfo(m_name);
        //获取文件
        m_curDdir="/";
        slot_getCurDirFileList();

        slot_getMyShare();

        InitDatabase(m_id);
        break;
    }
}

void CKernel::slot_dealRegisterRs(unsigned int lSendIP, char *buf, int nlen)
{
    STRU_REGISTER_RS* rs=(STRU_REGISTER_RS*)buf;

    switch(rs->result){
    case tel_is_exist:
        QMessageBox::about(m_loginDialog,"提示","电话已存在，注册失败");
        break;
    case name_is_exist:
        QMessageBox::about(m_loginDialog,"提示","昵称已存在，注册失败");
        break;
    case register_success:
        QMessageBox::about(m_loginDialog,"提示","注册成功");
        break;

    }
}

void CKernel::slot_dealUploadFileRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_UPLOAD_FILE_RS* rs = (STRU_UPLOAD_FILE_RS*)buf;

    //首先看结果是否为真
    if( !rs->result ) {
        qDebug()<<"上传失败";
        return;
    }
    //为真
    //获取文件信息
    if( m_mapTimestampToFileInfo.count( rs->timestamp ) == 0 ){
        qDebug() <<" not found" ;
        return;
    }

    FileInfo& info = m_mapTimestampToFileInfo[rs->timestamp];
    //更新fileid
    info.fileid = rs->fileid;
    //插入上传信息到"上传中"的控件里 todo
    slot_writeUploadTask(info);
    m_mainDialog->slot_insertUploadFile(info);
    //发送文件块(内容)请求
    STRU_FILE_CONTENT_RQ rq;

    rq.fileid = rs->fileid;
    rq.timestamp = rs->timestamp;
    rq.userid = m_id;
    rq.len = fread( rq.content , 1 , _DEF_BUFFER , info.pFile );

    SendData( (char*)&rq , sizeof(rq) );
}

void CKernel::slot_dealFileContentRs(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<< __func__;
    STRU_FILE_CONTENT_RS * rs = (STRU_FILE_CONTENT_RS *)buf;

    //找文件信息结构体
    if( m_mapTimestampToFileInfo.count( rs->timestamp ) == 0 ) {
        qDebug() << "file not found";
        return;
    }
    FileInfo & info = m_mapTimestampToFileInfo[ rs->timestamp ];

    //判断是否暂停
    while( info.isPause )
    {
        //sleep();
        QThread::msleep( 100 );
        //为了避免阻塞窗口线程，影响事件循环 ，加入下面的处理 将信号取出并执行
        QCoreApplication::processEvents( QEventLoop::AllEvents , 100 );
        if(m_quit) return;
    }
    //结果
    if( !rs->result ){
        //假 跳回
        fseek( info.pFile , -1 * (rs->len) , SEEK_CUR );
    }else{
        //真 pos +len
        info.pos += rs->len;
        // 更新上传进度 todo
        Q_EMIT SIG_updateUploadFileProgress(info.timestamp,info.pos);
        // 判断是否结束
        if( info.pos >= info.size ){
            slot_deleteUploadTask(info);
            //是  关闭文件 回收  返回
            fclose( info.pFile );
            m_mapTimestampToFileInfo.erase( rs->timestamp );

            m_mainDialog->slot_deleteAllFileInfo();
            slot_getCurDirFileList();
            return;
        }
    }

    //发文件块
    STRU_FILE_CONTENT_RQ rq;
    rq.fileid = rs->fileid;
    rq.timestamp = rs->timestamp;
    rq.userid = m_id;
    rq.len = fread( rq.content , 1 , _DEF_BUFFER , info.pFile );

    SendData((char*)&rq, sizeof(rq));
}

void CKernel::slot_dealGetFileInfoRs (unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<< __func__;
    // 拆包
    STRU_GET_FILE_INFO_RS * rs = (STRU_GET_FILE_INFO_RS *) buf;

    if (m_curDdir != QString::fromStdString ( rs->dir ) ) return;

    //先删除原来的
    m_mainDialog->slot_deleteAllFileInfo();
    // 获取元素
    int count = rs->count;

    for( int i = 0 ; i < count ; ++i ){
    FileInfo info;

    info.fileid = rs->fileInfo[i].fileid;
    info.type = QString::fromStdString( rs->fileInfo[i].fileType );
    info.name = QString::fromStdString( rs->fileInfo[i].name);
    info.size = rs->fileInfo[i].size;
    info.time = rs->fileInfo[i].time;

    // 插入到控件
    m_mainDialog->slot_insertFileInfo (info);
    }
}

void CKernel::slot_dealFileHeaderRq(unsigned int lSendIP, char *buf, int nlen)
{
    qDebug()<< __func__;
    // 拆包
       STRU_FILE_HEADER_RQ * rq = (STRU_FILE_HEADER_RQ *)buf;

       // 创建文件信息结构体 赋值
       FileInfo info;
       // 默认路径  sysPath(不含最后的'/') + dir + name
       // dir 可能有很多层 需要循环创建目录  todo
       QString tmpDir = QString::fromStdString( rq->dir );  // /NetDisk/111  1.txt
       QStringList dirList = tmpDir.split( "/" ); // 分割函数 NetDisk  111

       QString pathsum = m_sysPath;
       for( QString & node : dirList )
       {
           if( !node.isEmpty() ) {
               pathsum += "/";
               pathsum += node;

               QDir dir;
               if( !dir.exists( pathsum )){
                   dir.mkdir( pathsum );
               }
           }
       }

       info.name = QString::fromStdString(rq->fileName);
       info.dir = QString::fromStdString(rq->dir);
       info.absolutePath = QString("%1%2%3")
                          .arg(m_sysPath).arg(info.dir).arg(info.name);

       info.fileid = rq->fileid;
       info.md5 = QString::fromStdString(rq->md5);

       info.size = rq->size;
       info.time = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
       info.timestamp = rq->timestamp;
       info.type = "file";

       // 打开文件
       char pathbuf[1000] = "";
       Utf8ToGB2312(pathbuf, 1000, info.absolutePath);
       info.pFile = fopen(pathbuf, "wb");
       if (!info.pFile) {
           qDebug() << "file open fail";
           return;
       }

       // 保存下载信息到控件， m_mainDialog 是 MainDialog 类对象，且有 slot_insertDownloadFile 槽函数
       slot_writeDownloadTask(info);
       m_mainDialog->slot_insertDownloadFile(info);
       // 保存到 map 里面， m_mapTimestampToFileInfo 是用于存储的 map 成员变量
       m_mapTimestampToFileInfo[rq->timestamp] = info;

       // 写回复
       STRU_FILE_HEADER_RS rs;
       rs.fileid = rq->fileid;
       rs.result = 1;
       rs.timestamp = rq->timestamp;
       rs.userid = m_id;

       // 发送回复数据，假设 SendData 函数用于发送数据，需确保正确实现
       SendData((char*)&rs, sizeof(rs));
}

void CKernel::slot_dealFileContentRq(unsigned int lSendIP, char *buf, int nlen)
{

       // 拆包：将缓冲区转换为请求结构体
       STRU_FILE_CONTENT_RQ * rq = (STRU_FILE_CONTENT_RQ *)buf;

       // 检查文件信息是否存在（通过时间戳匹配）
       if (m_mapTimestampToFileInfo.count(rq->timestamp) == 0) {
           return; // 无对应文件信息，直接返回
       }

       // 获取文件信息引用
       FileInfo & info = m_mapTimestampToFileInfo[rq->timestamp];
       //判断是否暂停
       while( info.isPause )
       {
           //sleep();
           QThread::msleep( 100 );
           //为了避免阻塞窗口线程，影响事件循环 ，加入下面的处理 将信号取出并执行
           QCoreApplication::processEvents( QEventLoop::AllEvents , 100 );
           if(m_quit) return;
       }
       // 回复结构体初始化
       STRU_FILE_CONTENT_RS rs;

       // 写文件：将请求中的内容写入本地文件
       int len = fwrite(rq->content, 1, rq->len, info.pFile);
       if (len != rq->len) {
           // 写入失败：回退文件指针，标记失败
           rs.result = 0; // 0表示失败
           fseek(info.pFile, -1 * len, SEEK_CUR); // 回退到写入前的位置
       } else {
           // 写入成功：标记成功，更新文件位置
           rs.result = 1; // 1表示成功
           info.pos += len; // 累加已写入长度

           Q_EMIT SIG_updateDowloadFileProgress(rq->timestamp,info.pos);
           // 检查是否写入完成
           if (info.pos >= info.size) {
               slot_deleteDownloadTask(info);
               // 完成：关闭文件，从映射中移除
               fclose(info.pFile);
               m_mapTimestampToFileInfo.erase(rq->timestamp);
           }
       }

       // 填充回复结构体
       rs.fileid = rq->fileid;
       rs.len = rq->len;
       rs.timestamp = rq->timestamp;
       rs.userid = m_id;

       // 发送回复：将结果返回给客户端
       SendData((char*)&rs, sizeof(rs));
}

void CKernel::slot_dealAddFolderRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_ADD_FOLDER_RS * rs = (STRU_ADD_FOLDER_RS *)buf;

    //判断是否成功
    if( rs->result != 1 ) return;
    //先删除原来的
    m_mainDialog->slot_deleteAllFileInfo();
    //更新文件列表
    slot_getCurDirFileList();
}

void CKernel::slot_dealQuickUploadRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_QUICK_UPLOAD_RS* rs = (STRU_QUICK_UPLOAD_RS*)buf;

    //获取文件信息
    if( m_mapTimestampToFileInfo.count( rs->timestamp ) == 0 ) return;
    FileInfo & info = m_mapTimestampToFileInfo[rs->timestamp ];

    //关闭文件
    if( info.pFile )
        fclose(info.pFile);

    //写入上传已完成信息
    m_mainDialog->slot_insertUploadComplete( info );
    //发送刷新文件列表
    if( m_curDdir == info.dir ) //判断是不是当前目录
    {
        m_mainDialog->slot_deleteAllFileInfo();
        slot_getCurDirFileList();
    }
    //删除节点
    m_mapTimestampToFileInfo.erase( rs->timestamp );
}

void CKernel::slot_dealShareFileRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_SHARE_FILE_RS * rs = (STRU_SHARE_FILE_RS *)buf;

    //判断是否成功
    if( rs->result != 1 ) return;

    //刷新 发获取请求
    slot_getMyShare();
}

void CKernel::slot_dealMyShareRs(unsigned int lSendIP, char *buf, int nlen)
{
    // 拆包
    STRU_MY_SHARE_RS *rs = (STRU_MY_SHARE_RS *)buf;
    int count = rs->itemCount;
    // rs->items;

    // 遍历 分享文件的信息 添加到控件上面
    m_mainDialog->slot_deleteAllShareInfo();
    for (int i = 0; i < count; ++i) {
        m_mainDialog->slot_insertShareFileInfo(
            rs->items[i].name,
            rs->items[i].size,
            rs->items[i].time,
            rs->items[i].shareLink
        );
    }
}

void CKernel::slot_dealGetShareRs(unsigned int lSendIP, char *buf, int nlen)
{
    //拆包
    STRU_GET_SHARE_RS * rs = (STRU_GET_SHARE_RS *)buf;

    //根据结果
    if( rs->result == 0 ){
        //错误返回提示
        QMessageBox::about( m_mainDialog , "提示" , "获取分享失败");
    }else{
        //正确刷新
        if( QString::fromStdString( rs->dir ) == m_curDdir  ){
            slot_getCurDirFileList();
        }
    }
}

void CKernel::slot_dealFolderHeadRq(unsigned int lSendIP, char *buf, int nlen)
{
    // 1. 拆包：将缓冲区转成文件夹头请求结构体
    STRU_FOLDER_HEADER_RQ *rq = (STRU_FOLDER_HEADER_RQ *)buf;

    // （注：原代码里这两行被注释了，可能是调试残留）
    // rq->dir;
    // rq->fileName;


    // 2. 递归创建目录：按路径分割后循环创建多层目录
    //    示例路径：/NetDisk/111 → 分割为 ["NetDisk", "111"]（需处理空字符串）
    QString tmpDir = QString::fromStdString(rq->dir);    // 将 std::string 转 Qt 的 QString
    QStringList dirList = tmpDir.split("/");             // 按 / 分割路径

    QString pathsum = m_sysPath;                          // 基础路径（需确认 m_sysPath 定义）

    // 遍历分割后的目录节点，逐层创建
    for (QString &node : dirList) {
        if (!node.isEmpty()) {  // 跳过空节点（如路径开头的空字符串）
            pathsum += "/";
            pathsum += node;

            QDir dir;
            // 如果目录不存在，创建目录
            if (!dir.exists(pathsum)) {
                dir.mkdir(pathsum);
            }
        }
    }


    // 3. 创建最终目录（包含文件夹名）
    pathsum += "/";
    pathsum += QString::fromStdString(rq->fileName);     // 拼接文件夹名

    QDir dir;
    // 如果最终目录不存在，创建
    if (!dir.exists(pathsum)) {
        dir.mkdir(pathsum);
    }
}

void CKernel::slot_dealDeleteFileRs(unsigned int lSendIP, char *buf, int nlen)
{
    // 1. 拆包：将网络缓冲区转成删除响应结构体
    STRU_DELETE_FILE_RS *rs = (STRU_DELETE_FILE_RS *)buf;

    // 2. 判断删除结果，决定是否刷新文件列表
    if (rs->result == 1) {  // 假设 1 代表删除成功（需确认协议定义）
        // 将响应中的目录转成 Qt 的 QString，与当前目录比较
        if (QString::fromStdString(rs->dir) == m_curDdir) {
            // 删除当前目录的文件信息缓存
            m_mainDialog->slot_deleteAllFileInfo();
            // 重新获取当前目录的文件列表（刷新界面）
            slot_getCurDirFileList();
        }
    }
}

void CKernel::slot_dealContinueUploadRs(unsigned int lSendIP, char *buf, int nlen)
{
    // 拆包
    STRU_CONTINUE_UPLOAD_RS* rs = (STRU_CONTINUE_UPLOAD_RS*)buf;

    // 通过 map 拿到文件信息
    if (m_mapTimestampToFileInfo.count(rs->timestamp) == 0) return;
    FileInfo & info = m_mapTimestampToFileInfo[rs->timestamp];

    // 文件位置跳转 pos 更新 界面显示 百分比更新
    info.pos = rs->pos;
    fseek(info.pFile, rs->pos, SEEK_SET); // 从起始位置跳 pos 那么多

    m_mainDialog->slot_updateUploadFileProgress(info.timestamp, info.pos);

    // 发送文件块请求
    STRU_FILE_CONTENT_RQ rq;
    // 读文件
    int len = fread(rq.content, 1, _DEF_BUFFER, info.pFile);
    rq.len = len;
    rq.fileid = info.fileid;
    rq.timestamp = info.timestamp;
    rq.userid = m_id;

    SendData((char*)&rq, sizeof(rq));
}

//sql-----------------------------------------------------

void CKernel::InitDatabase(int id)
{
    m_sql = new CSqlite;

    // 首先 找到exe 去同级目录 /database/id.db
    QString path = QCoreApplication::applicationDirPath() + "/database/";
    // 先看路径是否存在 要不要创建
    QDir dir;
    if (!dir.exists(path)) {
        dir.mkdir(path);
    }
    path = path + QString("%1.db").arg(id);
    // 查看有没有这个文件
    QFileInfo info(path);
    if (info.exists()) {
        // 有直接加载
        // 连接
        m_sql->ConnectSql(path);

        QList<FileInfo> uploadTaskList;
        QList<FileInfo> downloadTaskList;

        slot_getUploadTask(uploadTaskList);
        slot_getDownloadTask(downloadTaskList);

        // 加载上传任务
        for (FileInfo &info : uploadTaskList) {
            // 如果这个文件没有了不能继续
            QFileInfo fi(info.absolutePath);
            if (!fi.exists()) continue;

            // 修改任务的初始状态
            info.isPause = 1;

            m_mainDialog->slot_insertUploadFile(info);
            //m_mainDialog->slot_updateUploadFileProgress(info.timestamp, fi.size());
            // 上传续传 控件 上看不到进行到多少
            // todo 获取当前位置

            // 同步控件的位置
        }
        // 加载下载任务
        for (FileInfo &info : downloadTaskList) {
            // 如果这个文件没有了不能继续
            QFileInfo fi(info.absolutePath);
            if (!fi.exists()) continue;

            // 修改任务的初始状态
            info.isPause = 1;
            info.pos = fi.size();

            m_mainDialog->slot_insertDownloadFile(info);
            m_mainDialog->slot_updateDownloadFileProgress(info.timestamp, fi.size());

            // 控件同步位置
        }
    } else {
        // 没有 创建表
        QFile file(path);
        if(!file.open(QIODevice::WriteOnly)) return;
        file.close();
        // 连接
        m_sql->ConnectSql(path);
        // 创建表
        QString sqlbuf = "create table t_upload"
"(timestamp int ,"
"f_id int ,"
"f_name varchar(260),"
"f_dir varchar(260),"
"f_time varchar(60),"
"f_size int,"
"f_md5 varchar(60),"
"f_type varchar(60),"
"f_absolutePath varchar(260));";
        m_sql->UpdateSql(sqlbuf);

        sqlbuf = "create table t_download"
"(timestamp int ,"
"f_id int ,"
"f_name varchar(260),"
"f_dir varchar(260),"
"f_time varchar(60),"
"f_size int,"
"f_md5 varchar(60),"
"f_type varchar(60),"
"f_absolutePath varchar(260));";
        m_sql->UpdateSql(sqlbuf);
    }
}

void CKernel::slot_writeUploadTask(FileInfo &info)
{
    QString sqlbuf = QString("insert into t_upload values( %1 , %2 , '%3' , '%4' , '%5' , %6 , '%7' ,'%8' ,'%9' );")
                     .arg(info.timestamp)
                     .arg(info.fileid)
                     .arg(info.name)
                     .arg(info.dir)
                     .arg(info.time)
                     .arg(info.size)
                     .arg(info.md5)
                     .arg(info.type)
                     .arg(info.absolutePath);
    m_sql->UpdateSql(sqlbuf);
}

void CKernel::slot_writeDownloadTask(FileInfo &info)
{
    QString sqlbuf = QString("insert into t_download values( %1 , %2 , '%3' , '%4' , '%5' , %6 , '%7' ,'%8' ,'%9' );")
                     .arg(info.timestamp)
                     .arg(info.fileid)
                     .arg(info.name)
                     .arg(info.dir)
                     .arg(info.time)
                     .arg(info.size)
                     .arg(info.md5)
                     .arg(info.type)
                     .arg(info.absolutePath);
    m_sql->UpdateSql(sqlbuf);
}

void CKernel::slot_deleteUploadTask(FileInfo &info)
{
    QString sqlbuf = QString("delete from t_upload where timestamp = %1;")
                     .arg(info.timestamp);
    m_sql->UpdateSql(sqlbuf);
}

void CKernel::slot_deleteDownloadTask(FileInfo &info)
{
    QString sqlbuf = QString("delete from t_download where timestamp = %1 and f_absolutePath = '%2'; ")
                     .arg(info.timestamp)
                     .arg(info.absolutePath);
    m_sql->UpdateSql(sqlbuf);
}

void CKernel::slot_getUploadTask(QList<FileInfo> &infoList)
{
    // 获取所有的任务
    QString sqlbuf = "select * from t_upload;";
    QStringList lst;
    m_sql->SelectSql(sqlbuf, 9, lst);
    /*
       timestamp int ,f_id int ,f_name varchar(260),f_dir varchar(260),
       f_time varchar(60),f_size int,f_md5 varchar(60),f_type varchar(60),
       f_absolutePath varchar(260)
    */
    while (lst.size() != 0) {
        FileInfo info;
        info.timestamp = QString(lst.front()).toInt(); lst.pop_front();
        info.fileid = QString(lst.front()).toInt(); lst.pop_front();
        info.name = lst.front(); lst.pop_front();
        info.dir = lst.front(); lst.pop_front();
        info.time = lst.front(); lst.pop_front();
        info.size = QString(lst.front()).toInt(); lst.pop_front();
        info.md5 = lst.front(); lst.pop_front();
        info.type = lst.front(); lst.pop_front();
        info.absolutePath = lst.front(); lst.pop_front();

        infoList.push_back(info);
    }
}

void CKernel::slot_getDownloadTask(QList<FileInfo> &infoList)
{
    //获取所有的任务
    QString sqlbuf = "select * from t_download;";
    QStringList lst;
    m_sql->SelectSql(sqlbuf, 9, lst);
    /*timestamp int ,f_id int ,f_name varchar(260),f_dir
    varchar(260),f_time varchar(60),f_size int,f_md5 varchar(60),f_type
    varchar(60),f_absolutePath varchar(260)*/
    while(lst.size() != 0){
        FileInfo info;
        info.timestamp = QString(lst.front()).toInt(); lst.pop_front();
        info.fileid = QString(lst.front()).toInt(); lst.pop_front();
        info.name = lst.front(); lst.pop_front();
        info.dir = lst.front(); lst.pop_front();
        info.time = lst.front(); lst.pop_front();
        info.size = QString(lst.front()).toInt(); lst.pop_front();
        info.md5 = lst.front(); lst.pop_front();
        info.type = lst.front(); lst.pop_front();
        info.absolutePath = lst.front(); lst.pop_front();

        infoList.push_back(info);
    }
}
