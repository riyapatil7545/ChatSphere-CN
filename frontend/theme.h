#pragma once
#include <QApplication>
#include <QColor>
#include <QPalette>

inline void applyDarkTheme(QApplication& app) {
    app.setStyle("Fusion");

    QPalette p(QColor(35, 40, 65), QColor(15, 18, 34));  // buttons, window
    p.setColor(QPalette::WindowText, Qt::white);
    p.setColor(QPalette::Text, Qt::white);
    p.setColor(QPalette::ButtonText, Qt::white);
    p.setColor(QPalette::Base, QColor(24, 28, 50));
    p.setColor(QPalette::Highlight, QColor(110, 90, 230));
    p.setColor(QPalette::PlaceholderText, QColor(140, 145, 170));
    app.setPalette(p);
}