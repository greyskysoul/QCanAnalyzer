#include "welcomewidget.h"
#include "ui_welcomewidget.h"
#include <QPainter>
#include <QApplication>
#include <QScreen>
#include <QPixmap>
#include <QEvent>
#include <QIcon>
#include <QPushButton>
#include <QSize>

WelcomeWidget::WelcomeWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WelcomeWidget)
{
    ui->setupUi(this);
    setAutoFillBackground(false);

    qreal devicePixel = QApplication::primaryScreen()->devicePixelRatio();

    const int iconSize = qMax(48, qRound(64 * devicePixel / 2));
    QPixmap icon(":/icon.png");
    ui->iconLabel->setPixmap(icon.scaled(iconSize, iconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ui->iconLabel->setStyleSheet("background: transparent;");

    const int titleSize = qMax(22, qRound(32 * devicePixel / 2));
    ui->titleLabel->setStyleSheet(
        QString("font-size: %1px; font-weight: 600; color: #202124; background: transparent;")
            .arg(titleSize));

    const int subSize = qMax(12, qRound(15 * devicePixel / 2));
    ui->subtitleLabel->setStyleSheet(
        QString("font-size: %1px; color: #5f6368; background: transparent; margin-bottom: 8px;")
            .arg(subSize));

    const int lineWidth = qMax(120, qRound(180 * devicePixel / 2));
    ui->dividerLine->setFixedWidth(lineWidth);
    ui->dividerLine->setStyleSheet("background-color: #1a73e8; border-radius: 1px;");

    const int descSize = qMax(11, qRound(13 * devicePixel / 2));
    ui->descLabel->setStyleSheet(
        QString("font-size: %1px; color: #5f6368; background: transparent; "
                "padding: 8px 24px;").arg(descSize));

    const int buttonWidth = qMax(280, qRound(320 * devicePixel / 2));
    const int buttonHeight = qMax(46, qRound(48 * devicePixel / 2));
    const QSize buttonSize(buttonWidth, buttonHeight);
    const QSize buttonIconSize(qMax(20, qRound(22 * devicePixel / 2)),
                               qMax(20, qRound(22 * devicePixel / 2)));

    const QString secondaryButtonStyle = QStringLiteral(
        "QPushButton { background:#ffffff; color:#3c4043; border:1px solid #dadce0;"
        " border-radius:8px; padding:0 18px; text-align:left; font-size:14px; font-weight:500; }"
        "QPushButton:hover { background:#f8faff; border-color:#1a73e8; }"
        "QPushButton:pressed { background:#e8f0fe; }"
        "QPushButton:focus { border:2px solid #1a73e8; }");

    const auto setupButton = [&](QPushButton *button, const QString &iconPath,
                                 const QString &style) {
        button->setFixedSize(buttonSize);
        button->setIcon(QIcon(iconPath));
        button->setIconSize(buttonIconSize);
        button->setCursor(Qt::PointingHandCursor);
        button->setStyleSheet(style);
    };

    setupButton(ui->loadWorkspaceBtn, QStringLiteral(":/resources/welcome/workspace.png"),
                secondaryButtonStyle);
    setupButton(ui->newSessionBtn, QStringLiteral(":/resources/welcome/new_session_menu.png"),
                secondaryButtonStyle);
    setupButton(ui->openSessionBtn, QStringLiteral(":/resources/welcome/open_session.png"),
                secondaryButtonStyle);

    connect(ui->loadWorkspaceBtn, &QPushButton::clicked,
            this, &WelcomeWidget::loadWorkspaceRequested);
    connect(ui->newSessionBtn, &QPushButton::clicked, this, &WelcomeWidget::newSessionRequested);
    connect(ui->openSessionBtn, &QPushButton::clicked,
            this, &WelcomeWidget::openSessionRequested);

    const int hintSize = qMax(10, qRound(12 * devicePixel / 2));
    ui->shortcutLabel->setStyleSheet(
        QString("font-size: %1px; color: #80868b; background: transparent;")
            .arg(hintSize));
}

WelcomeWidget::~WelcomeWidget()
{
    delete ui;
}

void WelcomeWidget::changeEvent(QEvent *event)
{
    if (event->type() == QEvent::LanguageChange) {
        ui->retranslateUi(this);
    }
    QWidget::changeEvent(event);
}

void WelcomeWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#f4f7fb"));

    const qreal cardWidth = qMin(qreal(580.0), qreal(width() - 48));
    const qreal cardHeight = qMin(qreal(620.0), qreal(height() - 48));
    const QRectF cardRect((width() - cardWidth) / 2.0,
                          (height() - cardHeight) / 2.0,
                          cardWidth, cardHeight);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(60, 64, 67, 18));
    painter.drawRoundedRect(cardRect.translated(0, 4), 16, 16);
    painter.setBrush(QColor("#ffffff"));
    painter.setPen(QColor("#e8eaed"));
    painter.drawRoundedRect(cardRect, 16, 16);
}
