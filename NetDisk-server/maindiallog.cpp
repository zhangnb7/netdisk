#include "maindiallog.h"
#include "ui_maindiallog.h"
#include"mytablewidgetitem.h"
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>
#include<QProgressBar>
#include<QProcess>
#include<QInputDialog>
MainDiallog::MainDiallog(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::MainDiallog)
{
    ui->setupUi(this);
    ui->sw_page->setCurrentIndex(0);

    ui->tw_cs->setCurrentIndex(2);
    this->setWindowTitle("网盘");
    this->setWindowFlags(Qt::WindowMinMaxButtonsHint|Qt::WindowCloseButtonHint);

    QAction * action_addFile=new QAction(QIcon(":/images/folder.png"),"新建文件");
    QAction * action_uploadFile=new QAction("上传文件");
    QAction * action_uploadFolder=new QAction("上传文件夹");

    //添加菜单项
    m_menuAddFile.addAction(action_addFile);
    m_menuAddFile.addSeparator();
    m_menuAddFile.addAction(action_uploadFile);
    m_menuAddFile.addAction(action_uploadFolder);

    connect(action_addFile,SIGNAL(triggered(bool)),this,SLOT(slot_addFile(bool)));
    connect(action_uploadFile,SIGNAL(triggered(bool)),this,SLOT(slot_uploadFile(bool)));
    connect(action_uploadFolder,SIGNAL(triggered(bool)),this,SLOT(slot_uploadFolder(bool)));

    QAction * action_downloadFile=new QAction("下载文件");
    QAction * action_shareFile=new QAction("分享文件");
    QAction * action_deleteFile=new QAction("删除文件");
    QAction * action_getShare=new QAction("获取分享");

    m_menuFileInfo.addAction (action_addFile);
    m_menuFileInfo.addSeparator (); // 加入分隔符
    m_menuFileInfo.addAction ( action_downloadFile );
    m_menuFileInfo.addAction ( action_shareFile );
    m_menuFileInfo.addAction ( action_deleteFile );
    m_menuFileInfo.addAction ( "收藏" );
    m_menuFileInfo.addSeparator (); // 加入分隔符
    m_menuFileInfo.addAction ( action_getShare );

    connect( action_downloadFile , SIGNAL( triggered(bool)) , this , SLOT(slot_downloadFile(bool)) );
    connect( action_shareFile , SIGNAL(triggered(bool)) , this , SLOT( slot_shareFile(bool)) );
    connect( action_deleteFile , SIGNAL(triggered(bool)) , this , SLOT( slot_deleteFile(bool)) );
    connect( action_getShare , SIGNAL(triggered(bool)) , this , SLOT( slot_getShare(bool)) );

    // 右键菜单触发连接
    connect(ui->table_xz, &QTableWidget::customContextMenuRequested, this,
            [this](QPoint) { this->m_menuDownload.exec(QCursor::pos()); });
    connect(ui->table_sc, &QTableWidget::customContextMenuRequested, this,
            [this](QPoint) { this->m_menuUpload.exec(QCursor::pos()); });

    // 添加菜单项
    QAction *actionUploadPause = new QAction("暂停");
    QAction *actionUploadResume = new QAction("开始");

    QAction *actionDownloadPause = new QAction("暂停");
    QAction *actionDownloadResume = new QAction("开始");

    m_menuUpload.addAction(actionUploadPause);
    m_menuUpload.addAction(actionUploadResume);
    //未实现
    m_menuUpload.addAction("全部暂停");
    m_menuUpload.addAction("全部开始");

    m_menuDownload.addAction(actionDownloadPause);
    m_menuDownload.addAction(actionDownloadResume);
    //未实现
    m_menuDownload.addAction("全部暂停");
    m_menuDownload.addAction("全部开始");

    //上传
    connect(actionUploadPause, &QAction::triggered, this, &MainDiallog::slot_uploadPause);
    connect(actionUploadResume, &QAction::triggered, this, &MainDiallog::slot_uploadResume);

    //下载
    connect(actionDownloadPause, &QAction::triggered, this, &MainDiallog::slot_downloadPause);
    connect(actionDownloadResume, &QAction::triggered, this, &MainDiallog::slot_downloadResume);
}

MainDiallog::~MainDiallog()
{
    delete ui;
}

void MainDiallog::closeEvent(QCloseEvent * event)
{
    if(QMessageBox::question(this,"退出提示","是否退出？")==QMessageBox::Yes){
        event->accept();
        Q_EMIT SIG_close();
    }else{
        event->ignore();
    }
}

void MainDiallog::slot_setInfo(QString name)
{
    ui->pb_name->setText(name);
}


void MainDiallog::on_pb_file_clicked()
{
    ui->sw_page->setCurrentIndex(0);
}


void MainDiallog::on_pb_cs_clicked()
{
    ui->sw_page->setCurrentIndex(1);
}


void MainDiallog::on_pb_fx_clicked()
{
    ui->sw_page->setCurrentIndex(2);
}


void MainDiallog::on_pb_newfile_clicked()
{
    m_menuAddFile.exec(QCursor::pos());
}

bool MainDiallog::slot_getFileInfoByTimestamp(int timestamp,FileInfo &info)
{
    //遍历所有第0列
    int rows = ui->table_xz->rowCount();

    for (int i = 0; i < rows; ++i) {
        MyTableWidgetItem *item0 = (MyTableWidgetItem *)ui->table_xz->item(i, 0);
        if (item0->m_info.timestamp == timestamp) {
            info= item0->m_info;
            return true;
        }
    }
    return false;
}

bool MainDiallog::slot_getUploadFileInfoByTimestamp(int timestamp,FileInfo &info)
{
    //遍历所有第0列
    int rows = ui->table_sc->rowCount();

    for (int i = 0; i < rows; ++i) {
        MyTableWidgetItem *item0 = (MyTableWidgetItem *)ui->table_sc->item(i, 0);
        if (item0->m_info.timestamp == timestamp) {
            return true;
        }
    }
    return false;
}

void MainDiallog::slot_addFile(bool flag)
{
    qDebug()<<__func__;

    qDebug() << __func__;
        // 弹出输入窗口
        QString name = QInputDialog::getText(this, "新建文件夹", "输入名称");

        QString tmp = name;
        // 空白符的处理
        if (name.isEmpty()
            || tmp.remove(" ").isEmpty()
            || name.length() > 100)
        {
            QMessageBox::about(this, "提示", "名字非法");
            return;
        }

        // 不可以用的名字 ... 名字
        // 一些非法字符：\ / : ? * < > | "
        if (name.contains("\\")
            || name.contains("/")
            || name.contains(":")
            || name.contains("?")
            || name.contains("*")
            || name.contains("<")
            || name.contains(">")
            || name.contains("|")
            || name.contains("\""))
        {
            QMessageBox::about(this, "提示", "名字非法");
            return;
        }

        // 判断是否现在已经存在 todo
        QString dir = ui->lb_path->text(); // 需确保 ui->lb_path 是有效控件
        Q_EMIT SIG_addFolder(name, dir);   // 发射添加文件夹信号
}

void MainDiallog::slot_uploadFile(bool flag)
{
    qDebug()<<__func__;
    //弹出窗口，选择文件
    QString path=QFileDialog::getOpenFileName(this,"选择文件","./");
    if(path.isEmpty())return;

    //发送信号 传递信息
    QString dir=ui->lb_path->text();
    Q_EMIT SIG_uploadFile(path,dir);
}

void MainDiallog::slot_uploadFolder(bool flag)
{
        qDebug() << __func__;
        //点击 弹出文件选择对话框 选择路径
        QString path = QFileDialog::getExistingDirectory( this , "选择文件夹" , "./");
        //判断非空
        if( path.isEmpty() ) return;
        //过滤 是否正在传 todo
        //发信号 上传什么路径的文件夹 ，到什么目录下面v
        Q_EMIT SIG_uploadFolder( path , ui->lb_path->text() );
}

void MainDiallog::slot_downloadFile(bool flag)
{
    qDebug() << __func__;
        //遍历列表
        int rows = ui->table_file->rowCount();
        QString dir = ui->lb_path->text();//获取目录
        for( int i = 0 ; i < rows ; ++i){
            //看选中的
            MyTableWidgetItem*item0 =(MyTableWidgetItem*)ui->table_file->item(i, 0);
            if( item0 ->checkState() == Qt::Checked ){
                //列表中有这个下载，不能开始 todo 过滤

                //获取类型
                if( item0->m_info.type == "file"){//发信号  下载文件 下载文件夹
                    Q_EMIT SIG_downloadFile( item0->m_info.fileid , dir);
                }else{
                    Q_EMIT SIG_downloadFolder( item0->m_info.fileid , dir);
                }
            }
        }
}

void MainDiallog::slot_shareFile(bool flag)
{
        qDebug() << __func__;
        //申请数组
        QVector<int> array;
        int count = ui->table_file->rowCount();
        //遍历所有项
        for (int i = 0; i < count; ++i) {
            MyTableWidgetItem *item0 = (MyTableWidgetItem *)ui->table_file->item(i, 0);
            //看是否是打钩的
            if (item0->checkState() == Qt::Checked) {
                //添加到数组里面
                array.push_back(item0->m_info.fileid);
            }
        }
        //发送信号
        Q_EMIT SIG_shareFile(array, ui->lb_path->text());

}

void MainDiallog::slot_deleteFile(bool flag)
{
    qDebug() << __func__;

    QVector<int> array;  // 存储勾选的文件ID
    int count = ui->table_file->rowCount();  // 获取文件列表的行数

    // 遍历文件列表，检查每一行的勾选状态
    for (int i = 0; i < count; ++i) {
        // 获取第 i 行第 0 列的自定义 item（需确保 MyTableWidgetItem 已定义）
        MyTableWidgetItem *item0 =
            (MyTableWidgetItem *)ui->table_file->item(i, 0);

        // 判断是否勾选
        if (item0->checkState() == Qt::Checked) {
            // 将勾选文件的 ID 加入数组
            array.push_back(item0->m_info.fileid);
        }
    }

    // 发送删除文件信号：传递勾选的文件ID数组 + 当前路径（lb_path 的文本）
    Q_EMIT SIG_deleteFile(array, ui->lb_path->text());
}

void MainDiallog::slot_deleteAllShareInfo()
{
    int rows = ui->table_fx->rowCount();
    for (int i = rows - 1; i >= 0; --i) {
        ui->table_fx->removeRow(i);
    }
}

void MainDiallog::slot_openPath(bool flag)
{
    // 获取触发信号的按钮
    QPushButton * button = (QPushButton *)QObject::sender();
    QString path = button->toolTip();

    // 替换路径分隔符（将 '/' 转为 '\'）
    path.replace( '/', '\\' );
    qDebug() << path;

    // 打开文件夹逻辑：通过 explorer 选中指定文件
    // 示例路径：D:\教学\项目辅导班\2020秋项目辅导-10月班\项目讲解\1101_2033安装mysql并测试.mp4

    // 通过 Qt 启动外部进程（explorer）
    QProcess process;
    QStringList lst;
    lst << QString("/select,") << path;

    // 启动 explorer 并选中目标文件
    process.startDetached( "explorer", lst );
}

void MainDiallog::slot_getShare(bool flag)
{
    qDebug() << __func__;
    //弹窗 输入分享码
    QString txt = QInputDialog::getText( this , "获取分享" , "输入分享码" );
    //过滤
    int code = txt.toInt();
    if( txt.length() != 9 || code < 100000000 || code > 999999999 ){
        QMessageBox::about( this , "提示" , "分享码非法");
        return;
    }
    //发送信号  什么目录下面 添加什么分享码的文件
    Q_EMIT SIG_getShareByLink( code , ui->lb_path->text() );
}


void MainDiallog::slot_uploadPause(bool flag)
{
    qDebug() << "上传暂停";
    int rows = ui->table_sc->rowCount();
        // 遍历上传表格行
        for (int i = 0; i < rows; ++i) {
            MyTableWidgetItem *item0 =
                (MyTableWidgetItem *)ui->table_sc->item(i, 0);
            // 检查 checkbox 是否勾选
            if (item0->checkState() == Qt::Checked) {
                QPushButton *button =
                    (QPushButton *)ui->table_sc->cellWidget(i, 5);
                // 按钮文字为“暂停”时，切换为“开始”并发暂停信号
                if (button->text() == "暂停") {
                    button->setText("开始");
                    // 发送暂停信号（isPause=1）
                    Q_EMIT SIG_setUploadPause(item0->m_info.timestamp, 1);
                }
            }
        }
}

void MainDiallog::slot_uploadResume(bool flag)
{
    qDebug() << "上传开始";
    int rows = ui->table_sc->rowCount();
    // 遍历上传表格行
    for (int i = 0; i < rows; ++i) {
        MyTableWidgetItem *item0 =
            (MyTableWidgetItem *)ui->table_sc->item(i, 0);
        // 检查 checkbox 是否勾选
        if (item0->checkState() == Qt::Checked) {
            QPushButton *button =
                (QPushButton *)ui->table_sc->cellWidget(i, 5);
            // 按钮文字为“开始”时，切换为“暂停”并发开始信号
            if (button->text() == "开始") {
                button->setText("暂停");
                // 发送开始信号（isPause=0）
                Q_EMIT SIG_setUploadPause(item0->m_info.timestamp, 0);
            }
        }
    }
}

void MainDiallog::slot_downloadPause(bool flag)
{
    qDebug() << "下载暂停";
    int rows = ui->table_xz->rowCount();
        // 遍历上传表格行
        for (int i = 0; i < rows; ++i) {
            MyTableWidgetItem *item0 =
                (MyTableWidgetItem *)ui->table_xz->item(i, 0);
            // 检查 checkbox 是否勾选
            if (item0->checkState() == Qt::Checked) {
                QPushButton *button =
                    (QPushButton *)ui->table_xz->cellWidget(i, 5);
                // 按钮文字为“暂停”时，切换为“开始”并发暂停信号
                if (button->text() == "暂停") {
                    button->setText("开始");
                    // 发送暂停信号（isPause=1）
                    Q_EMIT SIG_setDownloadPause(item0->m_info.timestamp, 1);
                }
            }
        }
}

void MainDiallog::slot_downloadResume(bool flag)
{
    qDebug() << "下载开始";
    int rows = ui->table_xz->rowCount();
    // 遍历上传表格行
    for (int i = 0; i < rows; ++i) {
        MyTableWidgetItem *item0 =
            (MyTableWidgetItem *)ui->table_xz->item(i, 0);
        // 检查 checkbox 是否勾选
        if (item0->checkState() == Qt::Checked) {
            QPushButton *button =
                (QPushButton *)ui->table_xz->cellWidget(i, 5);
            // 按钮文字为“开始”时，切换为“暂停”并发开始信号
            if (button->text() == "开始") {
                button->setText("暂停");
                // 发送开始信号（isPause=0）
                Q_EMIT SIG_setDownloadPause(item0->m_info.timestamp, 0);
            }
        }
    }
}
void MainDiallog::slot_insertUploadFile(FileInfo &info)
{
    qDebug()<<__func__;
    //列：
    //文件名 大小 时间 速率 按钮
    //1.新增一行 获取当前行+1 设置行数
    int rows = ui->table_sc->rowCount();
    ui->table_sc->setRowCount(rows + 1);
    //2.设置这一行的每一列控件( 添加对象 )

    MyTableWidgetItem *item0 = new MyTableWidgetItem;
    item0->siot_setInfo(info);

    ui->table_sc->setItem(rows, 0, item0);

    QTableWidgetItem *item1 = new QTableWidgetItem(
        FileInfo::getSize(info.size)
    );
    ui->table_sc->setItem(rows, 1, item1);

    QTableWidgetItem *item2 = new QTableWidgetItem(info.time);
    ui->table_sc->setItem(rows, 2, item2);

    QTableWidgetItem *item3 = new QTableWidgetItem("0KB/s");
    ui->table_sc->setItem(rows, 3, item3);

    //进度条
    QProgressBar* progress = new QProgressBar;
    progress->setMaximum(info.size);
    ui->table_sc->setCellWidget(rows, 4, progress);

    //按钮
    QPushButton *button = new QPushButton;
    if (info.isPause == 0) {
        button->setText("暂停");
    } else {
        button->setText("开始");
    }
    ui->table_sc->setCellWidget(rows, 5, button);
}

void MainDiallog::slot_insertUploadComplete(FileInfo &info)
{
    //列：文件名 大小 时间 上传完成
    //1.新增一行 获取当前行+1 设置行数
    int rows = ui->table_wc->rowCount();
    ui->table_wc->setRowCount(rows + 1);
    //2.设置这一行的每一列控件( 添加对象 )

    MyTableWidgetItem *item0 = new MyTableWidgetItem;
    item0->siot_setInfo(info);

    ui->table_wc->setItem(rows, 0, item0);

    QTableWidgetItem *item1 = new QTableWidgetItem(
        FileInfo::getSize(info.size)
    );
    ui->table_wc->setItem(rows, 1, item1);

    QTableWidgetItem *item2 = new QTableWidgetItem(info.time);
    ui->table_wc->setItem(rows, 2, item2);

    QTableWidgetItem *item3 = new QTableWidgetItem("已完成");
    ui->table_wc->setItem(rows, 3, item3);
}

void MainDiallog::slot_updateUploadFileProgress(int timestamp, int pos)
{
    //遍历所有项 第0列
    int row = ui->table_sc->rowCount();
    for( int i = 0 ; i < row ; ++i ){
        //取到每一个文件信息的时间戳 看是否一致
        MyTableWidgetItem * item0 = (MyTableWidgetItem *)ui->table_sc->item( i , 0 );
        if( item0->m_info.timestamp == timestamp ){
            //一致，更新进度
            QProgressBar * item4 = (QProgressBar *)ui->table_sc->cellWidget(i,4);
            item0->m_info.pos = pos;
            item4->setValue( pos );
            //看是否结束
            if( item4->value() >= item4->maximum() ){
                //是 删除这一项 添加到完成
                slot_insertUploadComplete( item0->m_info ) ;
                slot_deleteUploadFileByRow( i );

                //return
                return;
            }
        }
    }
}

void MainDiallog::slot_deleteUploadFileByRow(int row)
{
    ui->table_sc->removeRow(row);
}

void MainDiallog::slot_updateDownloadFileProgress(int timestamp, int pos)
{
    // 遍历所有行（第0列）
        int row = ui->table_xz->rowCount();
        for (int i = 0; i < row; ++i) {
            // 获取第0列的自定义项（MyTableWidgetItem）
            MyTableWidgetItem *item0 = (MyTableWidgetItem *)ui->table_xz->item(i, 0);

            // 匹配时间戳
            if (item0->m_info.timestamp == timestamp) {
                // 一致，更新进度
                QProgressBar *item4 = (QProgressBar *)ui->table_xz->cellWidget(i, 4);

                // 更新文件信息和进度条
                item0->m_info.pos = pos;
                item4->setValue(pos);

                // 检查是否完成
                if (item4->value() >= item4->maximum()) {
                    // 完成：删除当前行，添加到“已完成”列表

                    slot_insertDownloadComplete(item0->m_info);
                    slot_deleteDownloadFileByRow(i);
                    return;
                }
            }
        }
}

void MainDiallog::slot_deleteDownloadFileByRow(int row)
{
    ui->table_xz->removeRow(row);
}

void MainDiallog::slot_insertDownloadComplete(FileInfo &info)
{
    //列：文件名 大小 时间 上传完成
    //1.新增一行 获取当前行+1 设置行数
    int rows = ui->table_wc->rowCount();
    ui->table_wc->setRowCount(rows + 1);
    //2.设置这一行的每一列控件( 添加对象 )

    MyTableWidgetItem *item0 = new MyTableWidgetItem;
    item0->siot_setInfo(info);

    ui->table_wc->setItem(rows, 0, item0);

    QTableWidgetItem *item1 = new QTableWidgetItem(
        FileInfo::getSize(info.size)
    );
    ui->table_wc->setItem(rows, 1, item1);

    QTableWidgetItem *item2 = new QTableWidgetItem(info.time);
    ui->table_wc->setItem(rows, 2, item2);

    QPushButton * button = new QPushButton;
    button->setIcon( QIcon(":/images/folder.png") ); // 设置图标
    button->setFlat( true ); // 设置扁平样式
    button->setToolTip( info.absolutePath ); // 设置鼠标悬浮提示

    // 连接点击信号到槽函数
    connect( button, SIGNAL(clicked(bool)), this, SLOT(slot_openPath(bool)) );

    // 将按钮添加到表格的指定单元格
    ui->table_wc->setCellWidget( rows, 3, button );
}

void MainDiallog::slot_insertFileInfo (FileInfo &info)
{
    // 列：文件名 大小 时间
    //1. 新增一行 获取当前行 + 1 设置行数
    int rows = ui->table_file->rowCount () ;
    ui->table_file->setRowCount ( rows + 1);
    //2. 设置这一行的每一列控件 ( 添加对象 )

    MyTableWidgetItem *item0 = new MyTableWidgetItem;
    item0->siot_setInfo( info );

    ui->table_file->setItem( rows , 0 , item0 );
//这有问题 todo
    QString strSize;
    if(info.type=="file"){
        strSize=FileInfo::getSize(info.size);
    }else{
        strSize=" ";
    }

    QTableWidgetItem * item1 = new QTableWidgetItem(
    strSize);

    ui->table_file->setItem( rows , 1 , item1 );

    QTableWidgetItem * item2 = new QTableWidgetItem( info.time );
    ui->table_file->setItem( rows , 2 , item2 );
}

void MainDiallog::slot_insertDownloadFile(FileInfo &info)
{
    qDebug()<<__func__;
    //列：
    //文件名 大小 时间 速率 按钮
    //1.新增一行 获取当前行+1 设置行数
    int rows = ui->table_xz->rowCount();
    ui->table_xz->setRowCount(rows + 1);
    //2.设置这一行的每一列控件( 添加对象 )

    MyTableWidgetItem *item0 = new MyTableWidgetItem;
    item0->siot_setInfo(info);

    ui->table_xz->setItem(rows, 0, item0);

    QTableWidgetItem *item1 = new QTableWidgetItem(
        FileInfo::getSize(info.size)
    );
    ui->table_xz->setItem(rows, 1, item1);

    QTableWidgetItem *item2 = new QTableWidgetItem(info.time);
    ui->table_xz->setItem(rows, 2, item2);

    QTableWidgetItem *item3 = new QTableWidgetItem("0KB/s");
    ui->table_xz->setItem(rows, 3, item3);

    //进度条
    QProgressBar* progress = new QProgressBar;
    progress->setMaximum(info.size);
    ui->table_xz->setCellWidget(rows, 4, progress);

    //按钮
    QPushButton *button = new QPushButton;
    if (info.isPause == 0) {
        button->setText("暂停");
    } else {
        button->setText("开始");
    }
    ui->table_xz->setCellWidget(rows, 5, button);
}

void MainDiallog::on_table_file_cellClicked(int row, int column)
{
    // 切换 勾选和未勾选状态
    MyTableWidgetItem * item0 = (MyTableWidgetItem *) ui->table_file->item ( row , 0 );
    if ( item0->checkState () == Qt::Checked ){
    item0->setCheckState ( Qt::Unchecked);
    } else {
    item0->setCheckState ( Qt::Checked);
    }

}

//鼠标右键
void MainDiallog::on_table_file_customContextMenuRequested(const QPoint &pos)
{
    m_menuFileInfo.exec(QCursor::pos());
}

void MainDiallog::slot_deleteAllFileInfo()
{
    //ui->table_file->clear(); //删文字 不用这个 行数不变

    int rows = ui->table_file->rowCount();
    for( int i = rows -1 ; i >= 0 ; i--){
        ui->table_file->removeRow(i);
    }
}

void MainDiallog::on_table_file_cellDoubleClicked(int row, int column)
{
    //首先 拿到双击的那行的文件名字
        MyTableWidgetItem * item0 = (MyTableWidgetItem * )ui->table_file->item(row, 0 );

        // 判断是不是文件夹  是文件夹 可以跳转( 是文件 考虑 打开文件 todo )
        if( item0->m_info.type != "file" ){
            // 是文件夹 路径 拼接
            QString dir = ui->lb_path->text() + item0->m_info.name + "/";
            //设置路径 lb_path ->text
            ui->lb_path->setText( dir );
            //发送信号 -> 更新当前的目录  -> 刷新文件列表
            Q_EMIT SIG_changeDir( dir );
        }
}


void MainDiallog::on_pb_left_clicked()
{
       //获取目录
       QString path = ui->lb_path->text();
       //判断 "/" 结束
       if( path == "/" ) return;
       // 首先找到 最右边的 "/" 从他左边 开始再向右找 找"/"
       // /03/   left 取多少个长度
       path = path.left( path.lastIndexOf( "/" ) ); // -> /03
       //新的目录就是 找到的"/" 以及左边的所有字符
       path = path.left( path.lastIndexOf( "/" ) + 1 ); //  /
       qDebug() << path ;
       ui->lb_path->setText( path );
       //跳转路径
       Q_EMIT SIG_changeDir( path );
}

void MainDiallog::slot_insertShareFileInfo(QString name, int size, QString time, int shareLink)
{
    // 列：文件名 大小 时间 分享码
    // 1.新增一行 获取当前行+1 设置行数
    int rows = ui->table_fx->rowCount();
    ui->table_fx->setRowCount(rows + 1);

    // 2.设置这一行的每一列控件（添加对象）
    QTableWidgetItem *item0 = new QTableWidgetItem(name);
    ui->table_fx->setItem(rows, 0, item0);

    QTableWidgetItem *item1 = new QTableWidgetItem(FileInfo::getSize(size));
    ui->table_fx->setItem(rows, 1, item1);

    QTableWidgetItem *item2 = new QTableWidgetItem(time);
    ui->table_fx->setItem(rows, 2, item2);

    QTableWidgetItem *item3 = new QTableWidgetItem(QString::number(shareLink));
    ui->table_fx->setItem(rows, 3, item3);
}




void MainDiallog::on_table_sc_cellClicked(int row, int column)
{
    // 切换 勾选和未勾选状态
    MyTableWidgetItem * item0 = (MyTableWidgetItem *) ui->table_sc->item ( row , 0 );
    if ( item0->checkState () == Qt::Checked ){
    item0->setCheckState ( Qt::Unchecked);
    } else {
    item0->setCheckState ( Qt::Checked);
    }
}


void MainDiallog::on_table_xz_cellClicked(int row, int column)
{
    // 切换 勾选和未勾选状态
    MyTableWidgetItem * item0 = (MyTableWidgetItem *) ui->table_xz->item ( row , 0 );
    if ( item0->checkState () == Qt::Checked ){
    item0->setCheckState ( Qt::Unchecked);
    } else {
    item0->setCheckState ( Qt::Checked);
    }
}


void MainDiallog::on_table_wc_cellClicked(int row, int column)
{
    // 切换 勾选和未勾选状态
    MyTableWidgetItem * item0 = (MyTableWidgetItem *) ui->table_wc->item ( row , 0 );
    if ( item0->checkState () == Qt::Checked ){
    item0->setCheckState ( Qt::Unchecked);
    } else {
    item0->setCheckState ( Qt::Checked);
    }
}

