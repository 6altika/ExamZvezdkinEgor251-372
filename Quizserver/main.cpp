#include <QtCore/QCoreApplication>
#include <QtCore/QDebug>
#include "quizserver.h"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    qDebug() << "========================================";
    qDebug() << "  MULTIPLAYER QUIZ SERVER v2.0";
    qDebug() << "  Qt version:" << qVersion();
    qDebug() << "========================================";

    QuizServer server;

    if (!server.start(8080)) {
        return 1;
    }

    return app.exec();
}