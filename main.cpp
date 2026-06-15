#include <QtCore/QCoreApplication>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QTcpSocket>
#include <QtCore/QDebug>
#include <QtCore/QDateTime>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    qDebug() << "========================================";
    qDebug() << "TCP ECHO SERVER";
    qDebug() << "Qt version:" << qVersion();
    qDebug() << "========================================";

    QTcpServer server;

    // Запускаем сервер на порту 8080
    if (!server.listen(QHostAddress::LocalHost, 8080)) {
        qCritical() << "ОШИБКА: Не удалось запустить сервер!";
        qCritical() << "Причина:" << server.errorString();
        return 1;
    }

    qDebug() << "Сервер успешно запущен!";
    qDebug() << "Порт: 8080";
    qDebug() << "Ожидание подключений...";
    qDebug() << "Для остановки нажмите Ctrl+C";
    qDebug() << "========================================";

    // Обработчик новых подключений
    QObject::connect(&server, &QTcpServer::newConnection, [&]() {
        QTcpSocket* client = server.nextPendingConnection();

        if (client) {
            QString clientIP = client->peerAddress().toString();
            quint16 clientPort = client->peerPort();

            qDebug() << "[+] Новый клиент:" << clientIP << ":" << clientPort;

            // Отправляем приветствие
            QString welcome = "Добро пожаловать на TCP Echo Server!\r\n";
            welcome += "Введите любое сообщение, и я отправлю его обратно.\r\n";
            welcome += "Для выхода введите 'quit' или 'exit'\r\n";
            welcome += "> ";
            client->write(welcome.toUtf8());

            // Обработка входящих сообщений
            QObject::connect(client, &QTcpSocket::readyRead, [client, clientIP]() {
                QByteArray data = client->readAll();
                QString message = QString(data).trimmed();

                qDebug() << "  [<] От" << clientIP << ":" << message;

                // Проверка на выход
                if (message.toLower() == "quit" || message.toLower() == "exit") {
                    client->write("До свидания!\r\n");
                    client->flush();
                    client->disconnectFromHost();
                    qDebug() << "  [-] Клиент" << clientIP << "отключился по запросу";
                    return;
                }

                // Эхо-ответ
                QString response = "ECHO: " + message + "\r\n> ";
                client->write(response.toUtf8());
                client->flush();

                qDebug() << "  [>] Отправлено эхо:" << message;
            });

            // Обработка отключения
            QObject::connect(client, &QTcpSocket::disconnected, [client, clientIP]() {
                qDebug() << "[-] Клиент отключился:" << clientIP;
                client->deleteLater();
            });
        }
    });

    return app.exec();
}