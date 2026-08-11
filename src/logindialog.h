#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;
class CFApi;

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(CFApi *api, QWidget *parent = nullptr);
    QString token() const;

private slots:
    void onLoginClicked();

private:
    CFApi *m_api;
    QLineEdit *m_tokenEdit;
    QLabel *m_statusLabel;
    QPushButton *m_loginBtn;
    QString m_token;
};
