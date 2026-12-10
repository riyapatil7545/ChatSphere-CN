#include "dashboard_window.h"
#include "theme.h"
#include "../backend/common/network_utils.h"
#include <QApplication>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    applyDarkTheme(app);

    if (!startWinsock()) return 1;

    int result;
    {
        DashboardWindow window;
        window.show();
        result = app.exec();
    }   // server stops before Winsock does

    stopWinsock();
    return result;
}