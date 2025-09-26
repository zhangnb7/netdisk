#include "clogic.h"
#define DEF_PATH "/home/colin/NetDisk/"
void CLogic::setNetPackMap()
{
    NetPackMap(_DEF_PACK_REGISTER_RQ)    = &CLogic::RegisterRq;
    NetPackMap(_DEF_PACK_LOGIN_RQ)       = &CLogic::LoginRq;
    NetPackMap(_DEF_PACK_UPLOAD_FILE_RQ) = &CLogic::UploadFileRq;
    NetPackMap(_DEF_PACK_FILE_CONTENT_RQ) = &CLogic::FileContentRq;
    NetPackMap(_DEF_PACK_GET_FILE_INFO_RQ) = &CLogic::GetFileInfoRq;
    NetPackMap(_DEF_PACK_DOWNLOAD_FILE_RQ) = &CLogic::DownloadFileRq;
    NetPackMap(_DEF_PACK_DOWNLOAD_FOLDER_RQ) = &CLogic::DownloadFolderRq;
    NetPackMap(_DEF_PACK_FILE_HEADER_RS) = &CLogic::FileHeaderRs;
    NetPackMap(_DEF_PACK_FILE_CONTENT_RS) = &CLogic::FileContentRs;
    NetPackMap(_DEF_PACK_ADD_FOLDER_RQ) = &CLogic::AddFolderRq;
    NetPackMap(_DEF_PACK_SHARE_FILE_RQ) = &CLogic::ShareFileRq;
    NetPackMap(_DEF_PACK_MY_SHARE_RQ) = &CLogic::MyShareRq;
    NetPackMap(_DEF_PACK_GET_SHARE_RQ) = &CLogic::GetShareRq;
    NetPackMap(_DEF_PACK_DELETE_FILE_RQ) = &CLogic::DeleteFileRq;
    NetPackMap(_DEF_PACK_CONTINUE_DOWNLOAD_RQ) = &CLogic::ContinueDownloadRq;
    NetPackMap(_DEF_PACK_CONTINUE_UPLOAD_RQ) = &CLogic::ContinueUploadRq;



}

#define _DEF_COUT_FUNC_    cout << "clientfd:"<< clientfd << __func__ << endl;

//注册
void CLogic::RegisterRq(sock_fd clientfd,char* szbuf,int nlen)
{
    //cout << "clientfd:"<< clientfd << __func__ << endl;
    _DEF_COUT_FUNC_

    //拆包  tel password name
    STRU_REGISTER_RQ *rq = (STRU_REGISTER_RQ *)szbuf;
    STRU_REGISTER_RS  rs;
    // 根据tel 查看手机号是否存在
    char sqlstr[1000] = "";
    sprintf(sqlstr, "select u_tel from t_user where u_tel = '%s';", rq->tel);
    list<string> lstRes;
    bool res = m_sql->SelectMysql(sqlstr, 1, lstRes);

    if (!res)
        std::cout << "select fail: " << sqlstr << std::endl;

    if (lstRes.size() != 0) {
        //存在 返回
        rs.result = tel_is_exist;
    } else {
        //不存在 查看 查看昵称是否存在
        sprintf(sqlstr, "select u_tel from t_user where u_name = '%s';", rq->name);

        list<string> lstRes;

        bool res = m_sql->SelectMysql(sqlstr, 1, lstRes);
        if (!res)
            std::cout << "select fail: " << sqlstr << std::endl;
        if (lstRes.size() != 0) {
            //存在  返回
            rs.result = name_is_exist;
        } else {
            //不存在
            rs.result = register_success;
            // 注册成功，写入信息
            sprintf(sqlstr, "insert into t_user( u_tel , u_password , u_name ) values ('%s' , '%s' , '%s');", rq->tel, rq->password, rq->name);
            m_sql->UpdataMysql(sqlstr);

            // 取出该人的id
            sprintf(sqlstr, "select u_id from t_user where u_tel = '%s' and u_password = '%s';", rq->tel, rq->password);

            lstRes.clear();
            bool res = m_sql->SelectMysql(sqlstr, 1, lstRes);
            if (!res)
                std::cout << "select fail: " << sqlstr << std::endl;
            if (lstRes.size() != 0) {
                int id = stoi(lstRes.front());
                lstRes.pop_front();

                //网盘 : 创建该人对应的目录 id 命名
                // 默认路径 DEF_PATH  /home/colin/NetDisk/
                char pathbuf[_MAX_PATH] = "";
                sprintf(pathbuf, "%s%d/", DEF_PATH, id);

                //创建路径
                umask(0); //设置权限掩码
                mkdir(pathbuf, 0777); //创建目录 并设置权限0777
            }
        }
    }

    SendData(clientfd, (char*)&rs, sizeof(rs));
   
}

//登录
void CLogic::LoginRq(sock_fd clientfd ,char* szbuf,int nlen)
{
    //    cout << "clientfd:"<< clientfd << __func__ << endl;
    _DEF_COUT_FUNC_

            // 拆包：tel、password
            STRU_LOGIN_RQ *rq = (STRU_LOGIN_RQ *)szbuf;

    STRU_LOGIN_RS rs;
    // 根据手机号查询用户 id、密码、昵称
    char sqlstr[1000] = "";
    sprintf(sqlstr, "select u_id , u_password , u_name from t_user where u_tel = '%s';", rq->tel);
    list<string> lstRes;
    bool res = m_sql->SelectMysql(sqlstr, 3, lstRes);
    if (!res) {
        std::cout << "select fail: " << sqlstr << std::endl;
    }

    if (lstRes.size() == 0) {
        // 手机号不存在
        rs.result = user_not_exist;
    } else {
        // 提取查询结果（顺序：u_id、u_password、u_name）
        string strID = lstRes.front();
        lstRes.pop_front();
        string strPassword = lstRes.front();
        lstRes.pop_front();
        string strName = lstRes.front();
        lstRes.pop_front();

        // 校验密码
        if (strcmp(strPassword.c_str(), rq->password) != 0) {
            // 密码错误
            rs.result = password_error;
        } else {
            // 登录成功
            rs.result = login_success;
            int id = stoi(strID);  // 转换为用户ID
            rs.userid = id;
            strcpy(rs.name, strName.c_str());  // 赋值昵称

            // 维护用户在线状态（map：id -> UserInfo）
            UserInfo *info = nullptr;
            if (!m_mapIDToUserInfo.find(id, info)) {
                // 不存在则创建
                info = new UserInfo;
            } else {
                // 存在则处理（如强制下线，此处逻辑可扩展）
            }
            // 赋值用户信息
            info->name = strName;
            info->clientfd = clientfd;
            info->userid = id;
            // 写入map
            m_mapIDToUserInfo.insert(id, info);
        }
    }

    // 发送登录响应
    SendData(clientfd, (char*)&rs, sizeof(rs));
}

void CLogic::UploadFileRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    //拆包
    STRU_UPLOAD_FILE_RQ * rq = (STRU_UPLOAD_FILE_RQ *)szbuf;
    //查看是否秒传 todo
    {
    //判断这个文件是否已经上传过
    //根据 md5  state = 1 查数据库 得到id
    //(如果 state 是0 怎么处理? 客户端 给拒绝 或者挂起这个请求 )
    char sqlbuf[ 1000 ] ="";
    sprintf( sqlbuf , "select f_id from t_file where f_MD5 = '%s' and f_state = 1;" , rq->md5 );
    list<string> lstRes;
    bool res = m_sql->SelectMysql( sqlbuf , 1 , lstRes );
    if( !res ){
        cout << "select fail:"<<sqlbuf <<endl; return;
    }
    if( lstRes.size() > 0 ){//已上传 查到了
        int fileid = stoi( lstRes.front() ); lstRes.pop_front();

        //写入用户文件关系 由于有触发器 文件引用计数自动+1
        sprintf( sqlbuf , "insert into t_user_file ( u_id , f_id , f_dir , f_name , f_uploadtime ) values( %d , %d , '%s' , '%s' , '%s' );",
                 rq->userid , fileid , rq->dir , rq->fileName , rq->time  );

        res = m_sql->UpdataMysql( sqlbuf );
        if( !res ){
            printf( "update fail:%s\n" , sqlbuf );
        }

        //写回复包 客户端收到之后 就更新列表
        STRU_QUICK_UPLOAD_RS rs;
        rs.result = 1;
        rs.timestamp = rq->timestamp;
        rs.userid = rq->userid;
        //发送
        SendData( clientfd , (char*)&rs ,sizeof(rs));
        //返回
        return;
    }
}

    //不是秒传
    //文件信息创建 打开文件
    FileInfo *info = new FileInfo;
    char strpath[1000] = "";
    sprintf( strpath , "%s%d%s%s" , DEF_PATH , rq->userid , rq->dir , rq->md5 );
    //_DEF_PATH + userid + dir + name-md5
    info->absolutePath = strpath ;// 通过这个 写数据库 打开文件 文件名字 md5
    // 文件名字 md5
    info->dir = rq->dir ;
    info->fid;
    info->md5 = rq->md5;
    info->name = rq->fileName;
    info->size = rq->size;
    info->time = rq->time;
    info->type = rq->type;
    //使用linux 文件io 操作
    info->fileFd = open( strpath , O_CREAT| O_WRONLY | O_TRUNC , 00777  );
    if( info->fileFd < 0 ){
        std::cout << "file open fail" << std::endl;
        return;
    }

    //map存储文件信息
    int64_t user_time = rq->userid* getNumber() + rq->timestamp;
    m_mapTimestampToFileInfo.insert(user_time, info);

    //数据库记录
    //插入文件信息（引用计数 0 ，状态0 -> 上传结束后改为1 ）
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "insert into t_file ( f_size , f_path , f_MD5 , f_count , f_state , f_type ) values ( %d , '%s' , '%s',0 , 0 , 'file');", rq->size , strpath , rq->md5 );
    bool res = m_sql->UpdataMysql( sqlbuf );
    if( !res ){
        printf( "update fail:%s\n" , sqlbuf );
    }
    //查文件id
    sprintf( sqlbuf , "select f_id from t_file where f_path = '%s' and f_MD5 = '%s'" , strpath , rq->md5 );
    list<string> lstRes;
     res = m_sql->SelectMysql( sqlbuf , 1 , lstRes );
    if( !res ){
        printf( "Select fail:%s\n" , sqlbuf );
    }
    if( lstRes.size() > 0 )
        info->fid = stoi( lstRes.front() );

    lstRes.clear();

    //插入用户文件关系（由于触发器 引用计数 ->1 ）
    sprintf( sqlbuf , "insert into t_user_file ( u_id , f_id , f_dir , f_name , f_uploadtime ) values( %d , %d , '%s' , '%s' , '%s' );", rq->userid , info->fid, rq->dir , rq->fileName , rq->time  );

     res = m_sql->UpdataMysql( sqlbuf );
    if( !res ){
        printf( "update fail:%s\n" , sqlbuf );
    }

    //写回复包
    STRU_UPLOAD_FILE_RS rs;
    rs.fileid=info->fid;
    rs.result = 1;
    rs.timestamp = rq->timestamp;
    rs.userid = rq->userid;

    SendData( clientfd , (char*)&rs , sizeof(rs));
}
void CLogic::FileContentRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_
    //拆包
    STRU_FILE_CONTENT_RQ* rq = (STRU_FILE_CONTENT_RQ*)szbuf;


    //获取文件信息
    int64_t user_time = rq->userid * getNumber() + rq->timestamp;
    FileInfo * info = nullptr;

    if(!m_mapTimestampToFileInfo.find(user_time,info)  ){
        cout<< "file not found" <<endl;
        return;
    }
    STRU_FILE_CONTENT_RS rs;
    //写入
    int len = write( info->fileFd , rq->content , rq->len );
    if( len != rq->len ){
        //失败 跳回到读取之前
        rs.result = 0;
        lseek( info->fileFd , -1*len , SEEK_CUR );

    }else{
        //成功 pos更新位置
        rs.result = 1;
        info->pos += len;
        //看是否到达末尾
        if( info->pos >= info->size ){
            //是 关闭文件
            close( info->fileFd );

            //回收map节点
            m_mapTimestampToFileInfo.erase( user_time );
            delete info;
            info = nullptr;

            char sqlbuf[1000] = "";
            sprintf(sqlbuf, "update t_file set f_state = 1 where f_id = %d ;", rq->fileid);  // 根据文件ID更新状态
            bool res = m_sql->UpdataMysql(sqlbuf);  // 执行SQL更新（注意：函数名可能拼写错误，应为UpdateMysql）
            if (!res) {
                cout << "update fail :" << sqlbuf << endl;  // 打印更新失败的SQL语句
            }
        }
        //返回结果
        rs.fileid = rq->fileid;
        rs.len = rq->len;
        rs.timestamp = rq->timestamp;
        rs.userid = rq->userid;

        SendData( clientfd , (char*)&rs , sizeof(rs) );
    }
}

void CLogic::GetFileInfoRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_
    //拆包
    STRU_GET_FILE_INFO_RQ * rq = (STRU_GET_FILE_INFO_RQ *)szbuf;

    //根据 id  dir 查表(视图) 获取文件信息
    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "select f_id , f_name , f_size , f_uploadtime , f_type from user_file_info where u_id = %d and f_dir = '%s' and f_state = 1;" , rq->userid , rq->dir );

    list<string> lstRes;
    bool res = m_sql->SelectMysql( sqlbuf , 5 , lstRes );
    if(!res ){
        cout << "select fail:"<<sqlbuf <<endl;
        return;
    }
    if( lstRes.size() == 0 ) return;
    int count = lstRes.size() / 5;

    //写回复包
    int packlen =  sizeof(STRU_GET_FILE_INFO_RS) + count*sizeof(STRU_FILE_INFO);
    STRU_GET_FILE_INFO_RS * rs = (STRU_GET_FILE_INFO_RS *)malloc( packlen );

    rs->init();
    rs->count = count;
    strcpy( rs->dir , rq->dir );
    //rs->fileInfo

    for( int i = 0 ; i < count ; ++i )
    {
        int f_id = stoi( lstRes.front() ); lstRes.pop_front();
        string name = lstRes.front() ; lstRes.pop_front();
        int f_size = stoi( lstRes.front() ); lstRes.pop_front();
        string time = lstRes.front() ; lstRes.pop_front();
        string f_type = lstRes.front() ; lstRes.pop_front();

        rs->fileInfo[i].fileid = f_id;
        strcpy( rs->fileInfo[i].fileType , f_type.c_str() ) ;
        strcpy( rs->fileInfo[i].name , name.c_str() );
        strcpy( rs->fileInfo[i].time , time.c_str() );
        rs->fileInfo[i].size = f_size;
    }

    //发送
    SendData( clientfd , (char*)rs , packlen );
    //回收
    free( rs );
}

void CLogic::DownloadFileRq(sock_fd clientfd, char *szbuf, int nlen)
{

        _DEF_COUT_FUNC_;
        //拆包
        STRU_DOWNLOAD_FILE_RQ * rq = (STRU_DOWNLOAD_FILE_RQ *)szbuf;

        //查数据库 查什么? f_name , f_path , f_MD5 , f_size
        char sqlbuf[1000] = "";
        sprintf(sqlbuf, "select f_name , f_path , f_MD5 , f_size from user_file_info where u_id = %d and f_dir = '%s' and f_id = %d", rq->userid, rq->dir, rq->fileid );
        list<string> lstRes;
        bool res = m_sql->SelectMysql( sqlbuf , 4 , lstRes );
        if( !res ){
            cout << "select fail:"<< sqlbuf << endl;
            return;
        }
        //如果没有 返回
        if( lstRes.size() == 0 ) return;

        string strName = lstRes.front(); lstRes.pop_front();
        string strPath = lstRes.front(); lstRes.pop_front();
        string strMD5 = lstRes.front(); lstRes.pop_front();
        int size = stoi( lstRes.front() ); lstRes.pop_front();

        //有 写文件信息
        FileInfo * info = new FileInfo;
        info->absolutePath = strPath;
        info->dir = rq->dir;
        info->fid = rq->fileid;

        info->md5 = strMD5;
        info->name = strName;
        info->size = size ;
        info->type = "file";


        info->fileFd = open( info->absolutePath.c_str() , O_RDONLY );
        if( info->fileFd <= 0 ){
            cout << "file open fail" << endl;
            return;
        }

        //key求出来
        int64_t user_time = rq->userid* getNumber() + rq->timestamp;
        //存到map里面
        m_mapTimestampToFileInfo.insert( user_time , info);

        //发送文件头请求
        STRU_FILE_HEADER_RQ headrq;
        strcpy( headrq.dir , rq->dir );
        headrq.fileid = rq->fileid ;
        strcpy( headrq.fileName , info->name.c_str() );
        strcpy( headrq.md5, info->md5.c_str() );
        strcpy( headrq.fileType , "file");
        headrq.size = info->size;
        headrq.timestamp = rq->timestamp ;
        _DEF_COUT_FUNC_;
        SendData( clientfd , (char*)&headrq , sizeof(headrq) );

}

void CLogic::DownloadFolderRq(sock_fd clientfd, char *szbuf, int nlen)
{
    // 调试输出：打印函数调用（需确认 _DEF_COUT_FUNC_ 宏定义，通常是日志输出）
    _DEF_COUT_FUNC_;

    // 1. 拆包：将网络缓冲区转成请求结构体（需确保 STRU_DOWNLOAD_FOLDER_RQ 定义正确）
    STRU_DOWNLOAD_FOLDER_RQ* rq = (STRU_DOWNLOAD_FOLDER_RQ*)szbuf;

    // （注：原代码里这两行被注释了，可能是调试残留）
    // rq->dir;
    // rq->fileid;

    // 2. 构造 SQL 查询：从 user_file_info 表查文件信息
    //    需注意：直接用 sprintf + 用户输入（rq->dir 等）有 SQL 注入风险！
    char sqlbuf[1000] = "";
    sprintf( sqlbuf,
             "select f_type, f_id, f_name, f_path, f_MD5, f_size, f_dir "
             "from user_file_info "
             "where u_id = %d and f_dir = '%s' and f_id = %d;",
             rq->userid, rq->dir, rq->fileid );

    // 3. 执行查询：结果存到 lstRes，需查询 7 个字段（f_type, f_id, f_name, f_path, f_MD5, f_size, f_dir）
    list<string> lstRes;
    bool res = m_sql->SelectMysql( sqlbuf, 7, lstRes );

    // 4. 处理查询失败
    if( !res ){
        cout << "select fail:" << sqlbuf << endl;
        return;
    }

    // 5. 处理查询结果为空
    if( lstRes.size() == 0 ) return;

    // 6. 解析结果：按顺序取出字段（f_type 是第一个）
    string type = lstRes.front();
    lstRes.pop_front();  // 移除第一个元素，剩下的是 f_id, f_name 等

    // 7. 拿到请求的时间戳（从 rq 里取）
    int timestamp = rq->timestamp;

    // 8. 调用实际下载文件夹的逻辑：参数是用户ID、时间戳、客户端套接字、查询结果
    DownloadFolder( rq->userid, timestamp, clientfd, lstRes );
}

void CLogic::DownloadFolder(int userid, int& timestamp, sock_fd clientfd, list<string>& lstRes)
{
    // 1. 解析列表中的文件信息：按顺序取出字段
    int fileid = stoi(lstRes.front());
    lstRes.pop_front();

    string strName = lstRes.front();    // 文件名
    lstRes.pop_front();

    string strPath = lstRes.front();    // 文件路径
    lstRes.pop_front();

    string strMD5 = lstRes.front();     // 文件MD5
    lstRes.pop_front();

    int size = stoi(lstRes.front());    // 文件大小（字符串转 int）
    lstRes.pop_front();

    string dir = lstRes.front();        // 所在目录
    lstRes.pop_front();



    // 2. 发送“创建文件夹请求”给客户端
    STRU_FOLDER_HEADER_RQ rq;
    rq.timestamp = ++timestamp;        // 时间戳自增（处理唯一标识）
    strcpy(rq.dir, dir.c_str());       // 目录拷贝（无长度校验，有溢出风险！）
    rq.fileid = fileid;                // 设置文件ID
    strcpy(rq.fileName, strName.c_str());  // 文件名拷贝（同样无长度校验）

    // 发送创建文件夹的协议包
    SendData(clientfd, (char*)&rq, sizeof(rq));


    // 3. 拼接新目录：准备查询子文件/子文件夹
    string newdir = dir + strName + "/";


    // 4. 查询新目录下的所有文件信息（包含文件类型）
    //    风险：sprintf 拼接 + 用户路径，存在 SQL 注入可能！
    char sqlbuf[1000] = "";
    sprintf(sqlbuf,
            "select f_type, f_id, f_name, f_path, f_MD5, f_size, f_dir "
            "from user_file_info "
            "where u_id = %d and f_dir = '%s';",
            userid, newdir.c_str());

    list<string> newlstRes;
    bool res = m_sql->SelectMysql(sqlbuf, 7, newlstRes);  // 查询 7 个字段

    // 处理查询失败
    if (!res) {
        cout << "select fail:" << sqlbuf << endl;
        return;
    }


    // 5. 遍历查询结果：递归处理“文件”或“文件夹”
    while (newlstRes.size() != 0) {
        string type = newlstRes.front();  // 取出文件类型（f_type）
        newlstRes.pop_front();

        if (type == "file") {
            // 如果是文件，调用文件下载流程
            DownloadFile(userid, timestamp, clientfd, newlstRes);
        } else {
            // 如果是文件夹，递归调用自身（继续遍历子内容）
            DownloadFolder(userid, timestamp, clientfd, newlstRes);
        }
    }
}

void CLogic::DownloadFile(int userid, int& timestamp, sock_fd clientfd, list<string>& lstRes)
{
    // 1. 解析列表中的文件信息：按顺序取出 fileid、文件名、目录
    int fileid = stoi(lstRes.front());   // 字符串转 int（文件ID）
    lstRes.pop_front();

    string strName = lstRes.front();     // 文件名
    lstRes.pop_front();

    string dir = lstRes.front();         // 文件所在目录
    lstRes.pop_front();

    // （注：原代码里这行被注释了，可能是调试残留）
    // string type = lstRes.front();
    // lstRes.pop_front();


    // 2. 补充缺失的变量：需确保这些变量在作用域内（推测从其他逻辑传递或代码未完整显示）
    //    （注：实际代码需确认 strPath、strMD5、size 的来源，这里按截图逻辑补全）
    string strPath;     // 文件绝对路径（需确认赋值逻辑）
    string strMD5;      // 文件MD5（需确认赋值逻辑）
    int size;           // 文件大小（需确认赋值逻辑）


    // 3. 构造文件信息对象：初始化 FileInfo（需确保 FileInfo 结构体已定义）
    FileInfo* info = new FileInfo;
    info->absolutePath = strPath;  // 设置绝对路径
    info->dir = dir;               // 设置目录
    info->fid = fileid;            // 设置文件ID
    info->md5 = strMD5;            // 设置MD5
    info->name = strName;          // 设置文件名
    info->size = size;             // 设置文件大小
    info->type = "file";           // 标记为文件类型


    // 4. 打开文件：以只读方式打开绝对路径对应的文件
    info->fileFd = open(info->absolutePath.c_str(), O_RDONLY);
    if (info->fileFd <= 0) {       // 判断文件是否打开失败
        cout << "file open fail" << endl;
        return;
    }


    // 5. 生成唯一 key：用于 map 存储（需确认 getNumber() 函数定义，推测是生成固定数值）
    int64_t user_time = userid * getNumber() + (++timestamp);

    // 6. 存到 map：将文件信息关联到 user_time，方便后续管理
    m_mapTimestampToFileInfo.insert(user_time, info);


    // 7. 构造文件头请求：填充 STRU_FILE_HEADER_RQ 结构体（需确保该结构体已定义）
    STRU_FILE_HEADER_RQ headrq;
    strcpy(headrq.dir, dir.c_str());             // 拷贝目录
    headrq.fileid = fileid;                      // 设置文件ID
    strcpy(headrq.fileName, info->name.c_str()); // 拷贝文件名
    strcpy(headrq.md5, info->md5.c_str());       // 拷贝MD5
    strcpy(headrq.fileType, "file");             // 设置文件类型
    headrq.size = info->size;                    // 设置文件大小
    headrq.timestamp = timestamp;                // 设置时间戳


    // 8. 发送文件头：将文件元信息发送给客户端（如文件名、大小、MD5 等）
    SendData(clientfd, (char*)&headrq, sizeof(headrq));
}

void CLogic::FileHeaderRs(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
        // 拆包
        STRU_FILE_HEADER_RS* rs = (STRU_FILE_HEADER_RS*)szbuf;

        // 拿到文件信息
        int64_t user_time = rs->userid * getNumber() + rs->timestamp;
        FileInfo* info = nullptr;
        if (!m_mapTimestampToFileInfo.find(user_time, info)) return;

        // 发文件内容请求
        STRU_FILE_CONTENT_RQ rq;
        // 读文件
        rq.len = read(info->fileFd, rq.content, _DEF_BUFFER);
        if (rq.len < 0) {
            perror("read file error:");
            return;
        }
        rq.fileid = rs->fileid;
        rq.timestamp = rs->timestamp;
        rq.userid = rs->userid;

        SendData(clientfd, (char*)&rq, sizeof(rq));
}

void CLogic::FileContentRs(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_; // 假设是日志宏，需定义实际逻辑（如打印函数名）

        // 拆包：转换为回复结构体
        STRU_FILE_CONTENT_RS * rs = (STRU_FILE_CONTENT_RS *)szbuf;

        // 计算唯一标识（用户ID + 时间戳）
        int64_t user_time = rs->userid * getNumber() + rs->timestamp;
        FileInfo* info = nullptr;

        // 查找文件信息
        if (!m_mapTimestampToFileInfo.find(user_time, info)) {
            return; // 无对应文件信息，直接返回
        }

        // 判断操作结果
        if (rs->result != 1) {
            // 失败：回退文件指针
            lseek(info->fileFd, -1 * (rs->len), SEEK_CUR);
        } else {
            // 成功：更新文件位置
            info->pos += rs->len;

            // 检查是否文件已读完
            if (info->pos >= info->size) {
                // 关闭文件、清理资源
                close(info->fileFd);               // 关闭文件描述符
                m_mapTimestampToFileInfo.erase(user_time); // 从映射中移除
                delete info;                        // 释放内存
                info = nullptr;                     // 置空指针
                return;                             // 结束处理
            }
        }

        // 构造新的文件内容请求（继续发送文件数据）
        STRU_FILE_CONTENT_RQ rq;

        // 读文件：从文件描述符中读取数据到请求缓冲区
        rq.len = read(info->fileFd, rq.content, _DEF_BUFFER);
        if (rq.len == 0) {
            return; // 无数据可读，返回
        }
        if (rq.len < 0) {
            perror("read fail"); // 读文件失败，打印错误
            return;
        }

        // 填充请求字段
        rq.fileid = rs->fileid;
        rq.timestamp = rs->timestamp;
        rq.userid = rs->userid;

        // 发送请求：将文件内容继续发送给客户端
        SendData(clientfd, (char*)&rq, sizeof(rq));
}

void CLogic::AddFolderRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;

    //拆包
    STRU_ADD_FOLDER_RQ * rq = (STRU_ADD_FOLDER_RQ *)szbuf;

    //数据库写表 插入文件信息
    //f_size , f_path , f_count , f_MD5 , f_state , f_type
    char pathbuf[1000] = "";
    sprintf(pathbuf , "%s%d%s%s", DEF_PATH , rq->userid, rq->dir , rq->fileName );
    ///root/id/dir/name

    char sqlbuf[1000] = "";
    sprintf( sqlbuf , "insert into t_file ( f_size , f_path , f_count , f_MD5 , f_state , f_type ) values ( 0 , '%s', 0 , '?' , 1 , 'folder');" , pathbuf );

    bool res = m_sql->UpdataMysql( sqlbuf );
    if(!res ){
        cout << "update fail:"<<sqlbuf <<endl;
        return;
    }

    //查询 id
    sprintf( sqlbuf , "select f_id from t_file where f_path = '%s';" , pathbuf);
    list<string > lstRes;
    res = m_sql->SelectMysql( sqlbuf , 1 , lstRes );
    if(!res ){
        cout << "SelectMysql fail:"<<sqlbuf <<endl;
        return;
    }
    if(lstRes.size() == 0) return;

    int id = stoi( lstRes.front() ); lstRes.pop_front();

    //写入用户文件关系 -- 触发器引用计数会+1
    //u_id , f_id ,f_dir ,f_name , f_uploadtime
    sprintf( sqlbuf , "insert into t_user_file (u_id , f_id ,f_dir ,f_name , f_uploadtime ) values ( %d , %d , '%s' , '%s' , '%s');" , rq->userid , id , rq->dir , rq->fileName , rq->time );
    res = m_sql->UpdataMysql( sqlbuf );
    if(!res ){
        cout << "update fail:"<<sqlbuf <<endl;
        return;
    }

    //创建目录
    umask(0);
    mkdir( pathbuf , 0777);

    //写回复
    STRU_ADD_FOLDER_RS rs;
    rs.result = 1;
    rs.timestamp = rq->timestamp;
    rs.userid = rq->userid;
    //发送
    SendData( clientfd , (char*)&rs ,sizeof(rs) );
}

void CLogic::ShareFileRq(sock_fd clientfd, char *szbuf, int nlen)
{
    // 拆包
    STRU_SHARE_FILE_RQ *rq = (STRU_SHARE_FILE_RQ *)szbuf;

    // 随机生成分享链接
    // 分享码规则  9位分享码
    int link = 0;
    do {
        link = 1 + random() % 9;  // 随机出 1-9
        link *= 100000000;
        link += random() % 100000000;
        // 去重 查链接是否已经存在
        char sqlbuf[1000] = "";
        sprintf(sqlbuf, "select s_link from t_user_file where s_link = %d;", link);
        list<string> lstRes;
        bool res = m_sql->SelectMysql(sqlbuf, 1, lstRes);
        if (!res) {
            cout << "select fail " << sqlbuf << endl;
            return;
        }
        if (lstRes.size() > 0) {
            link = 0;
        }
    } while (link == 0);

    // 遍历所有文件，将其分享链接设置
    int itemCount = rq->itemCount;
    for (int i = 0; i < itemCount; ++i) {
        ShareItem(rq->userid, rq->fileidArray[i], rq->dir, rq->shareTime, link);
    }

    // 写回复
    STRU_SHARE_FILE_RS rs;
    rs.result = 1;
    SendData(clientfd, (char*)&rs, sizeof(rs));
}

void CLogic::ShareItem(int userid, int fileid, string dir, string time, int link) {
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "update t_user_file set s_link = '%d', s_linkTime = '%s' where u_id = %d and f_id = %d and f_dir = '%s';",
            link, time.c_str(), userid, fileid, dir.c_str());
    bool res = m_sql->UpdataMysql(sqlbuf);
    if (!res) {
        cout << "UpdataMysql fail " << sqlbuf << endl;
        return;
    }
}

void CLogic::MyShareRq(sock_fd clientfd, char *szbuf, int nlen)
{
    // 拆包
    STRU_MY_SHARE_RQ *rq = (STRU_MY_SHARE_RQ *)szbuf;

    // 根据用户ID查询分享文件列表，查询字段：f_name, f_size, s_linkTime, s_link
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "select f_name ,f_size, s_linkTime ,s_link from user_file_info where u_id = %d and s_link is not null  and s_linkTime is not null;", rq->userid);

    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 4, lst);
    if (!res) {
        cout << "select fail:" << sqlbuf << endl;
        return;
    }

    int count = lst.size();
    // 校验查询结果数量是否合法（需为4的倍数）
    if ((count / 4 == 0) || (count % 4 != 0)) {
        return;
    }
    count /= 4;

    // 构造回复数据包
    int packlen = sizeof(STRU_MY_SHARE_RS) + count * sizeof(STRU_MY_SHARE_FILE);
    STRU_MY_SHARE_RS *rs = (STRU_MY_SHARE_RS *)malloc(packlen);
    rs->init();
    rs->itemCount = count;

    for (int i = 0; i < count; ++i) {
        // 从查询结果列表中依次取出字段值
        string name = lst.front(); lst.pop_front();
        int size = stoi(lst.front()); lst.pop_front();
        string time = lst.front(); lst.pop_front();
        int link = stoi(lst.front()); lst.pop_front();

        // 填充到回复结构体
        strcpy(rs->items[i].name, name.c_str());
        rs->items[i].size = size;
        strcpy(rs->items[i].time, time.c_str());
        rs->items[i].shareLink = link;
    }

    // 发送回复数据
    SendData(clientfd, (char*)rs, packlen);
    free(rs);
}

void CLogic::GetShareRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    // 拆包
    STRU_GET_SHARE_RQ *rq = (STRU_GET_SHARE_RQ *)szbuf;

    // 根据分享码 查询到一系列文件
    // 查询属性: f_id  f_name f_dir(分享人的) f_type u_id(分享人的)
    char sqlbuf[1000] = "";
    sprintf(sqlbuf, "select f_id , f_name, f_dir , f_type ,u_id from user_file_info where s_link = %d;", rq->shareLink);
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 5, lst);
    if (!res) {
        cout << "select fail :" << sqlbuf << endl;
        return;
    }

    STRU_GET_SHARE_RS rs;
    if (lst.size() == 0) {
        rs.result = 0;
        SendData(clientfd, (char*)&rs, sizeof(rs));
        return;
    }

    rs.result = 1;
    if (lst.size() % 5 != 0) return;

    // 遍历文件列表
    while (lst.size() != 0) {
        int fileid = stoi(lst.front()); lst.pop_front();
        string name = lst.front(); lst.pop_front();
        string fromdir = lst.front(); lst.pop_front();
        string type = lst.front(); lst.pop_front();
        int fromuserid = stoi(lst.front()); lst.pop_front();

        if (type == "file") {
            // 如果是文件
            // 插入信息到 用户文件关系表
            GetShareByFile(rq->userid, fileid, rq->dir, name, rq->time);
        } else {
            // 如果是文件夹
            // 插入信息到 用户文件关系表
            // 拼接路径、递归遍历等逻辑
            GetShareByFolder(rq->userid, fileid, rq->dir, name, rq->time, fromuserid, fromdir);
        }
    }

    // 写回复包
    strcpy(rs.dir, rq->dir);
    // 发送
    SendData(clientfd, (char*)&rs, sizeof(rs));
}

void CLogic::GetShareByFile(int userid, int fileid, string dir, string name, string time) {
    char sqlbuf[1000] = "";
    sprintf(
        sqlbuf,
        "insert into t_user_file ( u_id, f_id, f_dir, f_name, f_uploadtime ) "
        "values( %d, %d, '%s', '%s', '%s' );",
        userid,
        fileid,
        dir.c_str(),
        name.c_str(),
        time.c_str()
    );

    bool res = m_sql->UpdataMysql(sqlbuf);
    if (!res) {
        printf("update fail:%s\n", sqlbuf);
    }
}

void CLogic::GetShareByFolder(int userid, int fileid, string dir, string name, string time, int fromuserid, string fromdir) {
    // 插入文件夹自身到用户文件关系表
    GetShareByFile(userid, fileid, dir, name, time);

    // 拼接新路径
    string newdir = dir + name + "/";
    string newfromdir = fromdir + name + "/";

    // 查询分享人文件夹下的子文件/文件夹
    char sqlbuf[1000] = "";
    sprintf(
        sqlbuf,
        "select f_id, f_name, f_type from user_file_info "
        "where u_id = %d and f_dir = '%s';",
        fromuserid,
        newfromdir.c_str()
    );

    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 3, lst);
    if (!res) {
        cout << "select fail :" << sqlbuf << endl;
        return;
    }

    // 遍历子文件/文件夹，递归处理
    while (!lst.empty()) {
        int fileid = stoi(lst.front()); lst.pop_front();
        string name = lst.front(); lst.pop_front();
        string type = lst.front(); lst.pop_front();

        if (type == "file") {
            // 子文件：直接插入
            GetShareByFile(userid, fileid, newdir, name, time);
        } else {
            // 子文件夹：递归处理
            GetShareByFolder(
                userid,
                fileid,
                newdir,
                name,
                time,
                fromuserid,
                newfromdir
            );
        }
    }
}

void CLogic::DeleteFileRq(sock_fd clientfd, char *szbuf, int nlen)
{
    // 1. 拆包：将网络缓冲区转成删除请求结构体
    STRU_DELETE_FILE_RQ *rq = (STRU_DELETE_FILE_RQ *)szbuf;

    // 2. 遍历文件ID数组，逐个删除
    for (int i = 0; i < rq->fileCount; ++i) {
        int fileid = rq->fileidArray[i];  // 当前要删除的文件ID
        // 调用实际删除逻辑（需确保 DeleteOneItem 已定义，参数需匹配）
        DeleteOneItem(rq->userid, fileid, rq->dir);
    }

    // 3. 构造删除响应：告知客户端删除结果
    STRU_DELETE_FILE_RS rs;
    rs.result = 1;  // 假设 1 代表删除成功（需确认协议定义）
    strcpy(rs.dir, rq->dir);  // 拷贝目录路径（strcpy 有溢出风险！）

    // 4. 发送响应给客户端
    SendData(clientfd, (char*)&rs, sizeof(rs));
}

void CLogic::DeleteOneItem(int userid, int fileid, string dir)
{
    // 1. 构造 SQL 查询：根据 userid、fileid、dir 查询文件类型、名称、路径
    //    风险：sprintf 拼接 + 用户输入，存在 SQL 注入可能！
    char sqlbuf[1000] = "";
    sprintf(sqlbuf,
            "select f_type, f_name, f_path "
            "from user_file_info "
            "where u_id = %d and f_id = %d and f_dir = '%s';",
            userid, fileid, dir.c_str());

    // 2. 执行查询：结果存到 lst，需返回 3 个字段（f_type, f_name, f_path）
    list<string> lst;
    bool res = m_sql->SelectMysql(sqlbuf, 3, lst);

    // 3. 处理查询失败
    if (!res) {
        cout << "SelectMysql fail:" << sqlbuf << endl;
        return;
    }

    // 4. 处理查询结果为空
    if (lst.size() == 0) return;

    // 5. 解析结果：按顺序取出 f_type, f_name, f_path
    string type = lst.front(); lst.pop_front();
    string name = lst.front(); lst.pop_front();
    string path = lst.front(); lst.pop_front();


    // 6. 根据类型删除：区分文件/文件夹
    if (type == "file") {
        // 如果是文件，调用文件删除逻辑（需实现 DeleteFile 函数）
        DeleteFile(userid, fileid, dir, path);
    } else {
        // 如果是文件夹，调用文件夹删除逻辑（需实现 DeleteFolder 函数）
        DeleteFolder(userid, fileid, dir, name);
    }
}

void CLogic::DeleteFile(int userid, int fileid, string dir, string path)
{
    // 1. 删除用户文件关联关系：操作 t_user_file 表
    //    风险：sprintf 拼接 + 用户输入，存在 SQL 注入可能！
    char sqlbuf[1000] = "";
    sprintf(sqlbuf,
            "delete from t_user_file "
            "where u_id = %d and f_id = %d and f_dir = '%s';",
            userid, fileid, dir.c_str());

    // 执行删除操作（需确保 UpdataMysql 是执行更新/删除的函数）
    bool res = m_sql->UpdataMysql(sqlbuf);

    // 处理删除失败
    if (!res) {
        cout << "delete fail:" << sqlbuf << endl;
        return;
    }


    // 2. 二次校验：查询 t_file 表，确认文件是否彻底无关联
    sprintf(sqlbuf,
            "select f_id from t_file "
            "where f_id = %d;",
            fileid);

    list<string> lst;
    res = m_sql->SelectMysql(sqlbuf, 1, lst);  // 查询 1 个字段（f_id）

    // 处理查询失败
    if (!res) {
        cout << "SelectMysql fail:" << sqlbuf << endl;
        return;
    }


    // 3. 若数据库无记录，删除本地文件
    if (lst.size() == 0) {
        // 调用 unlink 删除本地文件（需确保 path 是合法路径）
        unlink(path.c_str());
    }
}

void CLogic::DeleteFolder(int userid, int fileid, string dir, string name)
{
    // 1. 删除用户文件夹关联关系：操作 t_user_file 表
    //    风险：sprintf 拼接 + 用户输入，存在 SQL 注入可能！
    char sqlbuf[1000] = "";
    sprintf(sqlbuf,
            "delete from t_user_file "
            "where u_id = %d and f_id = %d and f_dir = '%s';",
            userid, fileid, dir.c_str());

    // 执行删除操作（需确保 UpdataMysql 是执行更新/删除的函数）
    bool res = m_sql->UpdataMysql(sqlbuf);

    // 处理删除失败
    if (!res) {
        cout << "delete fail:" << sqlbuf << endl;
        return;
    }


    // 2. 拼接新路径：准备查询子文件/子文件夹
    string newdir = dir + name + "/";


    // 3. 查询新路径下的所有文件信息（f_type, f_id, f_name, f_path）
    sprintf(sqlbuf,
            "select f_type, f_id, f_name, f_path "
            "from user_file_info "
            "where u_id = %d and f_dir = '%s';",
            userid, newdir.c_str());

    list<string> lst;
    res = m_sql->SelectMysql(sqlbuf, 4, lst);  // 查询 4 个字段

    // 处理查询失败
    if (!res) {
        cout << "SelectMysql fail:" << sqlbuf << endl;
        return;
    }


    // 4. 遍历查询结果，递归删除子文件/子文件夹
    while (lst.size() != 0) {
        // 按顺序解析：f_type, f_id, f_name, f_path
        string type = lst.front(); lst.pop_front();
        int childFileId = stoi(lst.front()); lst.pop_front();
        string childName = lst.front(); lst.pop_front();
        string childPath = lst.front(); lst.pop_front();

        // 根据类型递归删除
        if (type == "file") {
            // 如果是文件，调用文件删除逻辑
            DeleteFile(userid, childFileId, newdir, childPath);
        } else {
            // 如果是文件夹，递归调用自身
            DeleteFolder(userid, childFileId, newdir, childName);
        }
    }
}

void CLogic::ContinueDownloadRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    // 拆包
    STRU_CONTINUE_DOWNLOAD_RQ *rq = (STRU_CONTINUE_DOWNLOAD_RQ *)szbuf;

    // 看是否存在 文件信息
    int64_t user_time = rq->userid * getNumber() + rq->timestamp;
    FileInfo *info = nullptr;
    if (!m_mapTimestampToFileInfo.find(user_time, info)) {
        // 没有 创建文件信息 --由查表而来 添加到map
        info = new FileInfo;
        // 查数据库 查什么? f_name , f_path , f_MD5 , f_size
        char sqlbuf[1000] = "";
        sprintf(sqlbuf, "select f_name , f_path , f_MD5 , f_size from user_file_info where u_id = %d and f_dir = '%s' and f_id = %d",
                rq->userid, rq->dir, rq->fileid);
        list<string> lstRes;
        bool res = m_sql->SelectMysql(sqlbuf, 4, lstRes);
        if (!res) {
            cout << "select fail:" << sqlbuf << endl;
            return;
        }
        // 如果没有 返回
        if (lstRes.size() == 0) return;

        string strName = lstRes.front(); lstRes.pop_front();
        string strPath = lstRes.front(); lstRes.pop_front();
        string strMD5 = lstRes.front(); lstRes.pop_front();
        int size = stoi(lstRes.front()); lstRes.pop_front();

        // 有 写文件信息
        info->absolutePath = strPath;
        info->dir = rq->dir;
        info->fid = rq->fileid;
        info->md5 = strMD5;
        info->name = strName;
        info->size = size;
        info->type = "file";

        info->fileFd = open(info->absolutePath.c_str(), O_RDONLY);
        if (info->fileFd <= 0) {
            cout << "file open fail" << endl;
            return;
        }

        m_mapTimestampToFileInfo.insert(user_time, info);
    }
    // 现在有信息了
    // 文件指针跳转 pos位置 同步pos
    lseek(info->fileFd, rq->pos, SEEK_SET);  // SET是起始位置
    info->pos = rq->pos;

    // 读文件块 发送文件块请求
    STRU_FILE_CONTENT_RQ contentRq;
    contentRq.fileid = rq->fileid;
    contentRq.timestamp = rq->timestamp;
    contentRq.userid = rq->userid;

    contentRq.len = read(info->fileFd, contentRq.content, _DEF_BUFFER);
    SendData(clientfd, (char*)&contentRq, sizeof(contentRq));
}

void CLogic::ContinueUploadRq(sock_fd clientfd, char *szbuf, int nlen)
{
    _DEF_COUT_FUNC_;
    // 拆包
    STRU_CONTINUE_UPLOAD_RQ* rq = (STRU_CONTINUE_UPLOAD_RQ*)szbuf;

    int64_t user_time = rq->userid * getNumber() + rq->timestamp;
    // 需要看 map 中是否存在
    FileInfo* info = nullptr;
    if (!m_mapTimestampToFileInfo.find(user_time, info))
    {
        // 不存在 创建
        info = new FileInfo;
        info->dir = rq->dir;
        info->fid = rq->fileid;
        info->type = "file";

        // 查表 获取信息 查4列 分别是 f_path, f_md5, f_name, f_size
        char sqlbuf[1000] = "";
        sprintf(sqlbuf, "select f_name, f_path, f_size, f_MD5 "
                        "from user_file_info where u_id = %d "
                        "and f_id = %d and f_dir = '%s' and "
                        "f_state = 0 ;",
                rq->userid, rq->fileid, rq->dir);
        list<string> lst;
        bool res = m_sql->SelectMysql(sqlbuf, 4, lst);
        if (!res) {
            cout << "select fail:" << sqlbuf << endl;
            return;
        }
        if (lst.size() == 0) return;
        info->name = lst.front(); lst.pop_front();
        info->absolutePath = lst.front(); lst.pop_front();
        info->size = stoi(lst.front()); lst.pop_front();
        info->md5 = lst.front(); lst.pop_front();

        // 给 info 赋值 然后打开文件 info 加到 map 中
        info->fileFd = open(info->absolutePath.c_str(), O_WRONLY);
        if (info->fileFd <= 0) {
            cout << "file open fail:" << errno << endl;
            return;
        }
        m_mapTimestampToFileInfo.insert(user_time, info);
    }

    // 现在已经有这个信息了 lseek 跳转并读取文件当前写的位置(文件末尾) 更新 pos
    info->pos = lseek(info->fileFd, 0, SEEK_END);

    // 写回复 返回
    STRU_CONTINUE_UPLOAD_RS rs;
    rs.fileid = rq->fileid;
    rs.pos = info->pos;
    rs.timestamp = rq->timestamp;

    SendData(clientfd, (char*)&rs, sizeof(rs));
}
