#include <QApplication>
#include <QLabel>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QLabel window("ChatSphere - Qt is working!");
    window.resize(500, 300);
    window.show();

    return app.exec();
}