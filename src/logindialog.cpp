#include "logindialog.h"
#include "cfapi.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QJsonObject>
#include <QDesktopServices>
#include <QUrl>

LoginDialog::LoginDialog(CFApi *api, QWidget *parent)
    : QDialog(parent)
    , m_api(api)
{
    setWindowTitle("登录 Cloudflare");
    setMinimumWidth(480);

    auto *layout = new QVBoxLayout(this);

    auto *intro = new QLabel(QStringLiteral(
        "请输入 Cloudflare API Token。\n"
        "推荐使用 User API Token (cfut_ 前缀)：我的资料 → API 令牌。\n"
        "需添加 Zone:Read、DNS:Edit、Zone Settings:Edit 权限。"), this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto *row = new QHBoxLayout;
    row->addWidget(new QLabel("API Token:", this));
    m_tokenEdit = new QLineEdit(this);
    m_tokenEdit->setEchoMode(QLineEdit::Password);
    m_tokenEdit->setPlaceholderText("粘贴你的 API Token");
    row->addWidget(m_tokenEdit, 1);
    layout->addLayout(row);

    m_statusLabel = new QLabel(QString(), this);
    m_statusLabel->setWordWrap(true);
    layout->addWidget(m_statusLabel);

    m_loginBtn = new QPushButton("验证并登录", this);
    m_loginBtn->setObjectName("Primary");
    m_loginBtn->setDefault(true);
    auto *btnGetToken = new QPushButton("获取 API Token", this);
    btnGetToken->setToolTip("打开 Cloudflare 控制台的 API 令牌页面");
    auto *btnRow = new QHBoxLayout;
    btnRow->addWidget(m_loginBtn);
    btnRow->addWidget(btnGetToken);
    layout->addLayout(btnRow);

    connect(m_loginBtn, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(btnGetToken, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl(QStringLiteral("https://dash.cloudflare.com/profile/api-tokens")));
    });
    connect(m_tokenEdit, &QLineEdit::returnPressed, this, &LoginDialog::onLoginClicked);
    connect(m_tokenEdit, &QLineEdit::textChanged, this, [this](const QString &t) {
        const QString tt = t.trimmed();
        if (tt.startsWith("cfat_"))
            m_statusLabel->setText(QStringLiteral(
                "检测到 Account API Token (cfat_ 前缀)。它由账户创建、不绑定用户，"
                "只能看域名；若要管理 DNS/Zone 设置，需要在令牌里添加 Zone 级权限组"
                "(Zone: DNS Edit、Zone: Zone Settings Edit)。"));
        else if (tt.startsWith("cfut_"))
            m_statusLabel->setText(QStringLiteral("检测到 User API Token (cfut_ 前缀)。"));
        else if (tt.isEmpty())
            m_statusLabel->clear();
    });
}

QString LoginDialog::token() const
{
    return m_token;
}

void LoginDialog::onLoginClicked()
{
    const QString t = m_tokenEdit->text().trimmed();
    if (t.isEmpty()) {
        m_statusLabel->setText("请输入 Token");
        return;
    }
    m_loginBtn->setEnabled(false);
    m_statusLabel->setText("正在验证...");
    m_api->setToken(t);
    m_api->validateToken([this, t](bool ok, const QJsonObject &, const QString &err) {
        if (ok) {
            m_token = t;
            if (t.startsWith("cfat_"))
                m_statusLabel->setText(QStringLiteral(
                    "登录成功。注意：此 Account API Token 缺少 Zone 级权限，"
                    "DNS/设置功能可能不可用。"));
            else
                m_statusLabel->setText("验证通过");
            accept();
        } else {
            m_statusLabel->setText("登录失败: " + err);
            m_loginBtn->setEnabled(true);
        }
    });
}
