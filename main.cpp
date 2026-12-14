#include "mainwindow.h"
#include <QApplication>
#include <QDialog>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QUuid>
#include <QDir>
#include <QStandardPaths>
#include <QTableWidget>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QInputDialog>
#include <QColor>
#include <QBrush>
#include <QVariant>
#include <QStringList>
#include <QVector>

static QByteArray legacyHash(const QString &p, const QString &salt) {
    return QCryptographicHash::hash((salt+p).toUtf8(), QCryptographicHash::Sha256).toHex();
}
static QByteArray strongHash(const QString &p, const QString &salt) {
    const QByteArray key=p.toUtf8();
    QByteArray block=salt.toUtf8(); block.append(QByteArray("\0\0\0\1",4));
    QByteArray u=QMessageAuthenticationCode::hash(block,key,QCryptographicHash::Sha256), result=u;
    for(int i=1;i<600000;++i) { u=QMessageAuthenticationCode::hash(u,key,QCryptographicHash::Sha256); for(int j=0;j<result.size();++j) result[j]=char(result.at(j)^u.at(j)); }
    return QByteArray("pbkdf2:")+result.toHex();
}
static QString newSalt() { return QUuid::createUuid().toString(QUuid::WithoutBraces); }
static QString money(double n) { return QString("$%1").arg(n,0,'f',2); }
static const char *theme = "QDialog{background:#17212b;color:#e8eef5;} QLabel{color:#e8eef5;} QLineEdit,QTableWidget{background:#263746;color:white;border:1px solid #526779;} QLineEdit{padding:9px;} QHeaderView::section{background:#34495e;color:white;padding:8px;} QPushButton{padding:10px 16px;background:#16834a;color:white;border:0;border-radius:5px;font-weight:bold;} QPushButton#register{background:#34495e;} QPushButton#logout{background:#c93636;}";

class AdminDialog : public QDialog {
    QTableWidget *table;
    QLabel *summary;
    QVector<QJsonObject> records;
public:
    explicit AdminDialog() {
        setWindowTitle("Stock Trading Simulator - Admin"); resize(1000,620); setStyleSheet(theme);
        auto *layout=new QVBoxLayout(this);
        auto *top=new QHBoxLayout;
        auto *title=new QLabel("ADMIN CONTROL PANEL"); title->setStyleSheet("color:#29b6f6;font-size:25px;font-weight:bold;");
        auto *logout=new QPushButton("LOG OUT"); logout->setObjectName("logout"); logout->setFixedWidth(110);
        top->addWidget(title); top->addStretch(); top->addWidget(logout); layout->addLayout(top);
        summary=new QLabel; summary->setStyleSheet("font-size:16px;padding:12px;"); layout->addWidget(summary);
        table=new QTableWidget(0,6); table->setHorizontalHeaderLabels({"Trader","Cash","Portfolio","Equity","Total P/L","Trades / records"});
        table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); table->setEditTriggers(QAbstractItemView::NoEditTriggers); table->setSelectionBehavior(QAbstractItemView::SelectRows); table->setSelectionMode(QAbstractItemView::SingleSelection); layout->addWidget(table);
        auto *buttons=new QHBoxLayout; auto *refresh=new QPushButton("REFRESH DATA"); auto *view=new QPushButton("VIEW TRADER"); view->setObjectName("register"); buttons->addWidget(refresh); buttons->addWidget(view); layout->addLayout(buttons);
        connect(logout,&QPushButton::clicked,this,&QDialog::accept); connect(refresh,&QPushButton::clicked,this,[this]{reload();}); connect(view,&QPushButton::clicked,this,[this]{details();}); reload();
    }
private:
    void reload() {
        QSqlQuery q;
        if(!q.exec("SELECT u.username,a.data FROM users u LEFT JOIN account_data a ON u.username=a.username ORDER BY u.username")) { QMessageBox::critical(this,"Database error",q.lastError().text()); return; }
        table->setRowCount(0); records.clear(); double totalCash=0; int valid=0;
        while(q.next()) {
            QString user=q.value(0).toString(); QByteArray bytes=q.value(1).toByteArray(); QJsonParseError err; auto doc=QJsonDocument::fromJson(bytes,&err);
            bool ok=bytes.isEmpty() || (err.error==QJsonParseError::NoError && doc.isObject()); auto data=doc.object(); records.append(data);
            int row=table->rowCount(); table->insertRow(row); table->setItem(row,0,new QTableWidgetItem(user));
            if(!ok) { for(int i=1;i<6;++i) table->setItem(row,i,new QTableWidgetItem("Unavailable")); continue; }
            double cash=data.value("balance").toDouble(100000), portfolio=0, pl=data.value("realizedPL").toDouble();
            for(const auto &v:data.value("stocks").toArray()) { auto s=v.toObject(); int n=s.value("shares").toInt(); double price=s.value("price").toDouble(); portfolio+=n*price; pl+=n*(price-s.value("averageCost").toDouble()); }
            totalCash+=cash; ++valid;
            QStringList values={money(cash),money(portfolio),money(cash+portfolio),money(pl),QString::number(data.value("history").toArray().size())};
            for(int i=0;i<values.size();++i) { auto *item=new QTableWidgetItem(values[i]); if(i==3) item->setForeground(QBrush(QColor(pl<0?"#FF5555":"#20C878"))); table->setItem(row,i+1,item); }
        }
        summary->setText(QString("Registered traders: %1    |    Total available cash: %2    |    Readable accounts: %3").arg(table->rowCount()).arg(money(totalCash)).arg(valid));
    }
    void details() {
        int row=table->currentRow(); if(row<0||row>=records.size()) { QMessageBox::information(this,"Select trader","Select a trader first."); return; }
        if(table->item(row,1)->text()=="Unavailable") { QMessageBox::warning(this,"Data error","Account data could not be read."); return; }
        QDialog dialog(this); dialog.setWindowTitle("Trader details - "+table->item(row,0)->text()); dialog.resize(750,520); dialog.setStyleSheet(theme); auto *layout=new QVBoxLayout(&dialog);
        layout->addWidget(new QLabel("PORTFOLIO")); auto *holdings=new QTableWidget(0,4); holdings->setHorizontalHeaderLabels({"Symbol","Shares","Average cost","Last saved price"}); holdings->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch); holdings->setEditTriggers(QAbstractItemView::NoEditTriggers); layout->addWidget(holdings);
        auto data=records[row]; for(const auto &v:data.value("stocks").toArray()) { auto s=v.toObject(); int n=s.value("shares").toInt(); if(n<=0) continue; int r=holdings->rowCount(); holdings->insertRow(r); QStringList values={s.value("symbol").toString(),QString::number(n),money(s.value("averageCost").toDouble()),money(s.value("price").toDouble())}; for(int i=0;i<4;++i) holdings->setItem(r,i,new QTableWidgetItem(values[i])); }
        layout->addWidget(new QLabel("TRANSACTION / ORDER HISTORY")); auto *history=new QTableWidget(0,2); history->setHorizontalHeaderLabels({"Time","Record"}); history->horizontalHeader()->setSectionResizeMode(0,QHeaderView::ResizeToContents); history->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch); history->setEditTriggers(QAbstractItemView::NoEditTriggers); layout->addWidget(history);
        for(const auto &v:data.value("history").toArray()) { auto h=v.toObject(); int r=history->rowCount(); history->insertRow(r); history->setItem(r,0,new QTableWidgetItem(h.value("time").toString())); history->setItem(r,1,new QTableWidgetItem(h.value("message").toString())); }
        auto *close=new QPushButton("CLOSE"); layout->addWidget(close); connect(close,&QPushButton::clicked,&dialog,&QDialog::accept); dialog.exec();
    }
};

class LoginDialog : public QDialog {
    QLineEdit *usernameEdit,*passwordEdit; QString loggedInUser; bool admin=false;
public:
    LoginDialog() {
        setWindowTitle("Stock Trading Simulator - Login"); setFixedWidth(430); setStyleSheet(theme);
        auto *layout=new QVBoxLayout(this); auto *title=new QLabel("STOCK TRADING SIMULATOR\nLOGIN OR CREATE ACCOUNT"); title->setAlignment(Qt::AlignCenter); title->setStyleSheet("font-size:18px;font-weight:bold;color:#29b6f6;padding:12px;"); layout->addWidget(title);
        auto *form=new QFormLayout; usernameEdit=new QLineEdit; passwordEdit=new QLineEdit; passwordEdit->setEchoMode(QLineEdit::Password); form->addRow("Username:",usernameEdit); form->addRow("Password:",passwordEdit); layout->addLayout(form);
        auto *login=new QPushButton("TRADER LOGIN"); auto *reg=new QPushButton("REGISTER NEW ACCOUNT"); reg->setObjectName("register"); auto *adm=new QPushButton("ADMIN LOGIN"); adm->setObjectName("register"); layout->addWidget(login); layout->addWidget(reg); layout->addWidget(adm); connect(login,&QPushButton::clicked,this,[this]{authenticate(false);}); connect(reg,&QPushButton::clicked,this,[this]{registerUser();}); connect(adm,&QPushButton::clicked,this,[this]{authenticate(true);});
    }
    QString username() const {return loggedInUser;} bool isAdmin() const {return admin;}
private:
    void authenticate(bool asAdmin) {
        QString name=usernameEdit->text().trimmed(), password=passwordEdit->text(); if(name.isEmpty()||password.isEmpty()) {QMessageBox::warning(this,"Login","Enter username and password.");return;}
        QSqlQuery q; q.prepare(asAdmin?"SELECT username,salt,password_hash FROM administrators WHERE username=:u":"SELECT username,salt,password_hash FROM users WHERE username=:u"); q.bindValue(":u",name);
        if(!q.exec()) {QMessageBox::critical(this,"Database error",q.lastError().text());return;} if(!q.next()) {QMessageBox::warning(this,"Login failed","Invalid credentials.");return;}
        QString canonical=q.value(0).toString(), salt=q.value(1).toString(); QByteArray saved=q.value(2).toByteArray(); bool modern=saved.startsWith("pbkdf2:");
        if((modern?strongHash(password,salt):legacyHash(password,salt))!=saved) {QMessageBox::warning(this,"Login failed","Invalid credentials.");return;}
        q.finish(); if(!modern&&!asAdmin) {QString s=newSalt(); QSqlQuery upgrade; upgrade.prepare("UPDATE users SET salt=:s,password_hash=:h WHERE username=:u"); upgrade.bindValue(":s",s); upgrade.bindValue(":h",strongHash(password,s)); upgrade.bindValue(":u",canonical); upgrade.exec();}
        loggedInUser=canonical; admin=asAdmin; accept();
    }
    void registerUser() {
        QString name=usernameEdit->text().trimmed(), password=passwordEdit->text(); if(name.size()<3||password.size()<8) {QMessageBox::warning(this,"Registration","Username: at least 3 characters. Password: at least 8 characters.");return;}
        auto db=QSqlDatabase::database(); if(!db.transaction()) {QMessageBox::critical(this,"Database error",db.lastError().text());return;}
        QString salt=newSalt(); QSqlQuery q; q.prepare("INSERT INTO users(username,salt,password_hash) VALUES(:u,:s,:h)"); q.bindValue(":u",name); q.bindValue(":s",salt); q.bindValue(":h",strongHash(password,salt));
        if(!q.exec()) {db.rollback(); QMessageBox::warning(this,"Registration failed","Username may already exist.\n"+q.lastError().text());return;} q.finish(); q.prepare("INSERT INTO account_data(username,data) VALUES(:u,'')"); q.bindValue(":u",name); if(!q.exec()||!db.commit()) {db.rollback(); QMessageBox::critical(this,"Registration failed","Could not save account.");return;} QMessageBox::information(this,"Registered","Account created. Please log in."); passwordEdit->clear();
    }
};

int main(int argc,char *argv[]) {
    QApplication app(argc,argv);
    QString dir=QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); if(!QDir().mkpath(dir)) {QMessageBox::critical(nullptr,"Storage error","Could not create data directory.");return 1;}
    auto db=QSqlDatabase::addDatabase("QSQLITE"); db.setDatabaseName(dir+"/stock_trading_accounts.db"); if(!db.open()) {QMessageBox::critical(nullptr,"Database error",db.lastError().text());return 1;}
    QSqlQuery q; QStringList statements={"PRAGMA foreign_keys=ON","CREATE TABLE IF NOT EXISTS users(username TEXT PRIMARY KEY COLLATE NOCASE,salt TEXT NOT NULL,password_hash TEXT NOT NULL)","CREATE TABLE IF NOT EXISTS account_data(username TEXT PRIMARY KEY COLLATE NOCASE,data TEXT NOT NULL,FOREIGN KEY(username) REFERENCES users(username) ON DELETE CASCADE)","CREATE TABLE IF NOT EXISTS administrators(username TEXT PRIMARY KEY COLLATE NOCASE,salt TEXT NOT NULL,password_hash TEXT NOT NULL)"};
    for(const auto &sql:statements) if(!q.exec(sql)) {QMessageBox::critical(nullptr,"Database error",q.lastError().text());return 1;}
    if(!q.exec("SELECT COUNT(*) FROM administrators")||!q.next()) {QMessageBox::critical(nullptr,"Database error",q.lastError().text());return 1;} bool first=q.value(0).toInt()==0; q.finish();
    if(first) {
        bool ok=false; QString name=QInputDialog::getText(nullptr,"First-time admin setup","Choose administrator username:",QLineEdit::Normal,"admin",&ok).trimmed(); if(!ok) return 0;
        QString password=QInputDialog::getText(nullptr,"First-time admin setup","Choose administrator password (at least 12 characters):",QLineEdit::Password,QString(),&ok); if(!ok) return 0;
        if(name.size()<3||password.size()<12) {QMessageBox::warning(nullptr,"Setup","Invalid credentials. Restart to try again.");return 1;}
        QString confirm=QInputDialog::getText(nullptr,"Confirm password","Repeat administrator password:",QLineEdit::Password,QString(),&ok); if(!ok||confirm!=password) {QMessageBox::warning(nullptr,"Setup","Passwords do not match. Restart to try again.");return 1;}
        QString salt=newSalt(); q.prepare("INSERT INTO administrators(username,salt,password_hash) VALUES(:u,:s,:h)"); q.bindValue(":u",name);q.bindValue(":s",salt);q.bindValue(":h",strongHash(password,salt)); if(!q.exec()) {QMessageBox::critical(nullptr,"Setup error",q.lastError().text());return 1;} q.finish();
    }
    while(true) {LoginDialog login; if(login.exec()!=QDialog::Accepted) break; if(login.isAdmin()) {AdminDialog panel;panel.exec();} else {MainWindow window(login.username());window.show();app.exec();}}
    return 0;
}