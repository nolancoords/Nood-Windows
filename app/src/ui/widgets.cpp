#include "widgets.hpp"
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollArea>

namespace ui {

QLabel* text(const QString& value, const char* role) {
    auto* label = new QLabel(value);
    label->setWordWrap(true);
    if (role) label->setProperty("role", role);
    return label;
}

QPushButton* button(const QString& value, const char* role, std::function<void()> onClick) {
    auto* b = new QPushButton(value);
    b->setProperty("role", role);
    b->setCursor(Qt::PointingHandCursor);
    if (onClick) QObject::connect(b, &QPushButton::clicked, b, [onClick] { onClick(); });
    return b;
}

QPushButton* row(const QString& label, const QString& detail, std::function<void()> onClick) {
    auto* b = button({}, "flat", std::move(onClick));
    b->setAccessibleName(label);
    b->setMinimumHeight(40);
    auto* line = new QHBoxLayout(b);
    line->setContentsMargins(4, 0, 4, 0);
    auto* left = new QLabel(label);
    left->setStyleSheet("font-size: 17px;");
    left->setAttribute(Qt::WA_TransparentForMouseEvents);
    line->addWidget(left);
    line->addStretch();
    if (!detail.isEmpty()) {
        auto* right = text(detail, "muted");
        right->setWordWrap(false);
        right->setAttribute(Qt::WA_TransparentForMouseEvents);
        line->addWidget(right);
    }
    return b;
}

QWidget* page(QVBoxLayout*& body, bool scroll, QHBoxLayout** topBar, QHBoxLayout** footer) {
    auto* outer = new QWidget;
    auto* layout = new QVBoxLayout(outer);
    layout->setContentsMargins(24, 12, 24, 20);
    layout->setSpacing(topBar || footer ? 10 : 0);
    if (topBar) {
        *topBar = new QHBoxLayout;
        layout->addLayout(*topBar);
    }

    auto* across = new QHBoxLayout;
    across->setContentsMargins(0, 0, 0, 0);

    auto* column = new QWidget;
    column->setMaximumWidth(460);
    body = new QVBoxLayout(column);
    body->setContentsMargins(0, 0, scroll ? 10 : 0, 0);
    body->setSpacing(10);

    QWidget* content = column;
    if (scroll) {
        auto* area = new QScrollArea;
        area->setWidget(column);
        area->setWidgetResizable(true);
        area->setAlignment(Qt::AlignHCenter);
        area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        content = area;
    }
    across->addStretch();
    across->addWidget(content, 100);
    across->addStretch();
    layout->addLayout(across, 1);
    if (footer) {
        *footer = new QHBoxLayout;
        layout->addLayout(*footer);
    }
    return outer;
}

Ring::Ring(int diameter, QWidget* parent) : QWidget(parent) {
    setFixedSize(diameter, diameter);
}

void Ring::set(const QString& big, const QString& caption, double progress) {
    big_ = big;
    caption_ = caption;
    progress_ = progress;
    update();
}

void Ring::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF circle = QRectF(rect()).adjusted(3, 3, -3, -3);
    p.setPen(QPen(QColor("#2a2a2a"), 2));
    p.drawEllipse(circle);
    p.setPen(QPen(Qt::white, 2, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(circle, 90 * 16, static_cast<int>(-progress_ * 360 * 16));

    QFont f = font();
    f.setPixelSize(width() / 4);
    f.setWeight(QFont::Light);
    p.setFont(f);
    p.setPen(Qt::white);
    p.drawText(rect().adjusted(0, -width() / 10, 0, -width() / 10), Qt::AlignCenter, big_);
    f.setPixelSize(std::max(9, width() / 15));
    f.setWeight(QFont::Normal);
    p.setFont(f);
    p.drawText(rect().adjusted(0, width() / 3, 0, 0), Qt::AlignHCenter | Qt::AlignVCenter, caption_);
}

void Ring::mouseReleaseEvent(QMouseEvent* e) {
    if (onClick && rect().contains(e->position().toPoint())) onClick();
}

void Ring::keyPressEvent(QKeyEvent* e) {
    if (onClick && (e->key() == Qt::Key_Space || e->key() == Qt::Key_Return)) onClick();
    else QWidget::keyPressEvent(e);
}

}  // namespace ui
