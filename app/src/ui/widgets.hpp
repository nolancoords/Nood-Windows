#pragma once
#include <QPushButton>
#include <QWidget>
#include <functional>

class QLabel;
class QHBoxLayout;
class QVBoxLayout;

namespace ui {

QLabel* text(const QString& value, const char* role = nullptr);
QPushButton* button(const QString& value, const char* role, std::function<void()> onClick = {});
// A list row: label on the left, optional grey detail on the right.
QPushButton* row(const QString& label, const QString& detail = {}, std::function<void()> onClick = {});

// A centred column, optionally scrollable. Add content to the returned layout.
QWidget* page(QVBoxLayout*& body, bool scroll = false, QHBoxLayout** topBar = nullptr,
              QHBoxLayout** footer = nullptr);

// The ring with a big value and a caption inside. Clickable for the prayer rope.
class Ring : public QWidget {
public:
    Ring(int diameter, QWidget* parent = nullptr);
    void set(const QString& big, const QString& caption, double progress);
    std::function<void()> onClick;

protected:
    void paintEvent(QPaintEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;

private:
    QString big_, caption_;
    double progress_ = 0;
};

}  // namespace ui
