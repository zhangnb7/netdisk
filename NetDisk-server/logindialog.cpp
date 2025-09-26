#include "logindialog.h"
#include "ui_logindialog.h"
#include<QMessageBox>
#include<QRegExp>
LoginDialog::LoginDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::LoginDialog)
{
    ui->setupUi(this);

    setWindowTitle("登录&&注册");

    ui->tabWidget->setCurrentIndex(0);
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

void LoginDialog::on_pb_login_clicked()
{

    QString tel=ui->le_tel->text();
    QString password=ui->le_password->text();



    if(tel.isEmpty()||password.isEmpty()){
        QMessageBox::about(this,"提示","输入为空");
        return;
    }

    QRegExp exp("^1[3456789][0-9]\{9\}$");
    bool res=exp.exactMatch(tel);
    if(!res){
        QMessageBox::about(this,"提示","手机号非法");
        return;
    }
    if(password.size()>15){
        QMessageBox::about(this,"提示","密码过长<15");
        return;
    }


    Q_EMIT SIG_loginCommit(tel,password);
}


void LoginDialog::on_pb_clear_clicked()
{

    ui->le_password->setText("");
    ui->le_tel->setText("");


}


void LoginDialog::on_pb_login_1_clicked()
{
    QString name=ui->le_name->text();
    QString tel=ui->le_tel_1->text();
    QString password=ui->le_password_1->text();
    QString password_2=ui->le_password_2->text();

    QString tmpName=name;
    if(tel.isEmpty()||name.isEmpty()||password.isEmpty()||password_2.isEmpty()||tmpName.remove(" ").isEmpty()){
        QMessageBox::about(this,"提示","输入为空");
        return;
    }

    QRegExp exp("^1[3456789][0-9]{9}$");
    bool res=exp.exactMatch(tel);
    if(!res){
        QMessageBox::about(this,"提示","手机号非法");
        return;
    }
    if(password.size()>15){
        QMessageBox::about(this,"提示","密码过长<15");
        return;
    }
    if(password!=password_2){
        QMessageBox::about(this,"提示","密码不一致");
        return;
    }

    QStringList sensitiveWords = {"敏感词1", "敏感词2", "敏感词3", "不良词汇", "%"};
    if(name.size()>10){
        QMessageBox::about(this,"提示","昵称过长<10");
        return;
    }
    foreach(const QString& word, sensitiveWords) {
        if(name.contains(word, Qt::CaseInsensitive)) {
            QMessageBox::about(this, "提示", "昵称包含不适当内容，请修改");
            return;
        }
    }
    Q_EMIT SIG_registerCommit(tel,password,name);
}


void LoginDialog::on_pb_clear_1_clicked()
{
    ui->le_name->setText("");
    ui->le_password_1->setText("");
    ui->le_password_2->setText("");
    ui->le_tel_1->setText("");
}

