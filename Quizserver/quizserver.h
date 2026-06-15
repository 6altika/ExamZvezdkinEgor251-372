#ifndef QUIZSERVER_H
#define QUIZSERVER_H

#include <QtCore/QObject>
#include <QtNetwork/QTcpServer>
#include <QtNetwork/QTcpSocket>
#include <QtCore/QVector>
#include <QtCore/QTimer>
#include <QtCore/QStringList>

struct Question {
    QString text;
    QString answer;
};

struct QuizClient {
    QTcpSocket* socket;
    int score;
    int questionIndex;
    QString name;
    QString ip;
    bool hasAnswered;
};

class QuizServer : public QObject
{
    Q_OBJECT

public:
    QuizServer(QObject* parent = nullptr);
    bool start(quint16 port);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();
    void onAnswerTimeout();

private:
    void startGame();
    void askNextQuestion();
    void showQuestionResults();
    void endGame();
    void broadcastMessage(const QString& message);
    void broadcastPlayerCount();
    void sendMessage(QTcpSocket* socket, const QString& message);

    QTcpServer* server;
    QVector<QuizClient> activeClients;
    const int MAX_CLIENTS = 3;
    bool gameActive = false;
    int currentQuestionIndex = 0;
    int totalQuestions;
    QTimer* answerTimer;
    QVector<Question> questions;
};

#endif // QUIZSERVER_H