#include "quizserver.h"
#include <QtCore/QDebug>
#include <QtCore/QDateTime>

QuizServer::QuizServer(QObject* parent) : QObject(parent) {
    server = new QTcpServer(this);

    // Вопросы викторины
    questions = {
        {"Stolica Francii?", "Parizh"},
        {"Skolko budet 2 + 2 * 2?", "6"},
        {"Qt - eto yazyk programmirovaniya? (da/net)", "net"},
        {"Kakoy port ispolzuetsya dlya HTTP?", "80"},
        {"Rasshirenie fayla iskhodnogo koda C++?", "cpp"},
        {"Skolko bit v bayte?", "8"}
    };

    totalQuestions = questions.size();
    answerTimer = new QTimer(this);

    connect(server, &QTcpServer::newConnection, this, &QuizServer::onNewConnection);
    connect(answerTimer, &QTimer::timeout, this, &QuizServer::onAnswerTimeout);
}

bool QuizServer::start(quint16 port) {
    if (!server->listen(QHostAddress::Any, port)) {
        qCritical() << "[ERROR] Failed to start server:" << server->errorString();
        return false;
    }

    qDebug() << "========================================";
    qDebug() << "MULTIPLAYER QUIZ SERVER";
    qDebug() << "========================================";
    qDebug() << "Port:" << port;
    qDebug() << "Max players:" << MAX_CLIENTS;
    qDebug() << "Questions:" << totalQuestions;
    qDebug() << "========================================";
    qDebug() << "Waiting for players...";
    qDebug() << "";

    return true;
}

void QuizServer::sendMessage(QTcpSocket* socket, const QString& message) {
    socket->write(message.toUtf8());
    socket->flush();
}

void QuizServer::onNewConnection() {
    QTcpSocket* clientSocket = server->nextPendingConnection();
    QString clientIP = clientSocket->peerAddress().toString();

    if (clientIP.startsWith("::ffff:")) {
        clientIP = clientIP.mid(7);
    }

    if (gameActive) {
        QString msg = "GAME ALREADY IN PROGRESS. Try later.\n";
        sendMessage(clientSocket, msg);
        clientSocket->disconnectFromHost();
        qDebug() << "[REJECTED]" << clientIP << "- game in progress";
        return;
    }

    if (activeClients.size() >= MAX_CLIENTS) {
        QString msg = "SERVER BUSY. Max " + QString::number(MAX_CLIENTS) + " players. Try later.\n";
        sendMessage(clientSocket, msg);
        clientSocket->disconnectFromHost();
        qDebug() << "[REJECTED]" << clientIP << "- server busy";
        return;
    }

    QuizClient newClient;
    newClient.socket = clientSocket;
    newClient.score = 0;
    newClient.questionIndex = 0;
    newClient.name = "Player_" + QString::number(activeClients.size() + 1);
    newClient.ip = clientIP;
    newClient.hasAnswered = false;

    activeClients.append(newClient);

    qDebug() << "[CONNECTED]" << newClient.name << "(" << clientIP << ")";
    qDebug() << "  Players in lobby:" << activeClients.size() << "/" << MAX_CLIENTS;

    QString welcomeMsg = "\n";
    welcomeMsg += "========================================\n";
    welcomeMsg += "     WELCOME TO THE QUIZ!\n";
    welcomeMsg += "========================================\n";
    welcomeMsg += "Your name: " + newClient.name + "\n";
    welcomeMsg += "Players in lobby: " + QString::number(activeClients.size()) + "/" + QString::number(MAX_CLIENTS) + "\n";
    welcomeMsg += "========================================\n";
    sendMessage(clientSocket, welcomeMsg);

    connect(clientSocket, &QTcpSocket::readyRead, this, &QuizServer::onReadyRead);
    connect(clientSocket, &QTcpSocket::disconnected, this, &QuizServer::onDisconnected);

    broadcastPlayerCount();

    if (activeClients.size() == MAX_CLIENTS && !gameActive) {
        qDebug() << "";
        qDebug() << "[GAME]" << MAX_CLIENTS << "players connected! Game starts in 3 seconds...";

        broadcastMessage("\n========================================\n");
        broadcastMessage(QString::number(MAX_CLIENTS) + " players connected!\n");
        broadcastMessage("Game starts in 3 seconds...\n");
        broadcastMessage("========================================\n");

        QTimer::singleShot(3000, this, &QuizServer::startGame);
    }
}

void QuizServer::onReadyRead() {
    QTcpSocket* client = qobject_cast<QTcpSocket*>(sender());
    if (!client || !gameActive) return;

    QByteArray data = client->readAll();
    QString answer = QString(data).trimmed().toLower();

    int clientIndex = -1;
    for (int i = 0; i < activeClients.size(); i++) {
        if (activeClients[i].socket == client) {
            clientIndex = i;
            break;
        }
    }

    if (clientIndex == -1) return;

    if (activeClients[clientIndex].hasAnswered) {
        sendMessage(client, "You already answered this question!\n");
        return;
    }

    QString correctAnswer = questions[currentQuestionIndex].answer.toLower();

    if (answer == correctAnswer) {
        activeClients[clientIndex].score++;
        activeClients[clientIndex].hasAnswered = true;
        sendMessage(client, "CORRECT! +1 point\n");
        sendMessage(client, "Your score: " + QString::number(activeClients[clientIndex].score) + "\n");
        qDebug() << "  " << activeClients[clientIndex].name << "answered correctly";
    } else {
        activeClients[clientIndex].hasAnswered = true;
        sendMessage(client, "WRONG\n");
        sendMessage(client, "Correct answer: " + correctAnswer + "\n");
        sendMessage(client, "Your score: " + QString::number(activeClients[clientIndex].score) + "\n");
        qDebug() << "  " << activeClients[clientIndex].name << "made a mistake";
    }

    client->disconnect(SIGNAL(readyRead()), this, SLOT(onReadyRead()));

    bool allAnswered = true;
    for (const QuizClient& c : activeClients) {
        if (!c.hasAnswered) {
            allAnswered = false;
            break;
        }
    }

    if (allAnswered) {
        answerTimer->stop();
        showQuestionResults();
    }
}

void QuizServer::onDisconnected() {
    QTcpSocket* client = qobject_cast<QTcpSocket*>(sender());

    for (int i = 0; i < activeClients.size(); i++) {
        if (activeClients[i].socket == client) {
            qDebug() << "[DISCONNECTED]" << activeClients[i].name << "left the game";
            activeClients.remove(i);
            break;
        }
    }

    if (gameActive) {
        broadcastMessage("\n!!! GAME INTERRUPTED - player disconnected !!!\n");
        endGame();
    } else {
        broadcastPlayerCount();
    }
}

void QuizServer::startGame() {
    if (activeClients.size() != MAX_CLIENTS) {
        qDebug() << "[GAME] Not enough players. Waiting...";
        return;
    }

    gameActive = true;
    currentQuestionIndex = 0;

    for (int i = 0; i < activeClients.size(); i++) {
        activeClients[i].score = 0;
        activeClients[i].hasAnswered = false;
        activeClients[i].name = "Player_" + QString::number(i + 1);
    }

    qDebug() << "========================================";
    qDebug() << "[GAME] QUIZ STARTED!";
    qDebug() << "Players:" << activeClients.size();
    qDebug() << "Questions:" << totalQuestions;
    qDebug() << "========================================";

    broadcastMessage("\n");
    broadcastMessage("========================================\n");
    broadcastMessage("          GAME STARTED!\n");
    broadcastMessage("========================================\n");
    broadcastMessage("Total questions: " + QString::number(totalQuestions) + "\n");
    broadcastMessage("Each correct answer: +1 point\n");
    broadcastMessage("Time limit: 60 seconds\n");
    broadcastMessage("========================================\n");

    QTimer::singleShot(2000, this, &QuizServer::askNextQuestion);
}

void QuizServer::askNextQuestion() {
    if (!gameActive) return;

    if (currentQuestionIndex >= totalQuestions) {
        endGame();
        return;
    }

    for (int i = 0; i < activeClients.size(); i++) {
        activeClients[i].hasAnswered = false;
        connect(activeClients[i].socket, &QTcpSocket::readyRead, this, &QuizServer::onReadyRead);
    }

    Question& q = questions[currentQuestionIndex];

    QString questionMsg = "\n";
    questionMsg += "========================================\n";
    questionMsg += "QUESTION " + QString::number(currentQuestionIndex + 1) + "/" + QString::number(totalQuestions) + "\n";
    questionMsg += "========================================\n";
    questionMsg += q.text + "\n";
    questionMsg += "----------------------------------------\n";
    questionMsg += "Your answer: ";

    broadcastMessage(questionMsg);

    qDebug() << "[QUESTION]" << (currentQuestionIndex + 1) << "/" << totalQuestions << ":" << q.text;

    answerTimer->start(15000);
}

void QuizServer::onAnswerTimeout() {
    answerTimer->stop();

    if (!gameActive) return;

    qDebug() << "[TIMEOUT] Time's up!";

    for (QuizClient& client : activeClients) {
        client.socket->disconnect(SIGNAL(readyRead()), this, SLOT(onReadyRead()));
        if (!client.hasAnswered) {
            sendMessage(client.socket, "\n!!! TIME'S UP! You didn't answer !!!\n");
            qDebug() << "  " << client.name << "did not answer in time";
        }
    }

    showQuestionResults();
}

void QuizServer::showQuestionResults() {
    if (!gameActive) return;

    QString results = "\n";
    results += "----------------------------------------\n";
    results += "QUESTION " + QString::number(currentQuestionIndex + 1) + " RESULTS\n";
    results += "----------------------------------------\n";

    for (const QuizClient& client : activeClients) {
        results += "  " + client.name + ": " + QString::number(client.score) + " points\n";
    }
    results += "----------------------------------------\n";

    broadcastMessage(results);

    qDebug() << "[RESULTS]";
    for (const QuizClient& client : activeClients) {
        qDebug() << "  " << client.name << ":" << client.score;
    }

    currentQuestionIndex++;

    QTimer::singleShot(3000, this, &QuizServer::askNextQuestion);
}

void QuizServer::endGame() {
    gameActive = false;
    answerTimer->stop();

    qDebug() << "";
    qDebug() << "========================================";
    qDebug() << "[GAME OVER]";

    QString finalMessage = "\n";
    finalMessage += "========================================\n";
    finalMessage += "           GAME OVER!\n";
    finalMessage += "========================================\n\n";
    finalMessage += "FINAL SCORE:\n";

    int maxScore = -1;
    QStringList winners;

    for (const QuizClient& client : activeClients) {
        finalMessage += "  " + client.name + ": " + QString::number(client.score) + " points\n";
        if (client.score > maxScore) {
            maxScore = client.score;
            winners.clear();
            winners.append(client.name);
        } else if (client.score == maxScore) {
            winners.append(client.name);
        }
    }

    finalMessage += "\n";

    if (winners.size() == 1) {
        finalMessage += "WINNER: " + winners[0] + "!\n";
        finalMessage += "\nwin\n";
        qDebug() << "[RESULT] WIN -" << winners[0];
    } else {
        finalMessage += "DRAW between: " + winners.join(", ") + "\n";
        finalMessage += "\ntry again\n";
        qDebug() << "[RESULT] TRY AGAIN - draw";
    }

    finalMessage += "\nConnection will be closed...\n";
    finalMessage += "========================================\n";

    broadcastMessage(finalMessage);

    QTimer::singleShot(3000, [this]() {
        for (QuizClient& client : activeClients) {
            client.socket->disconnectFromHost();
            client.socket->deleteLater();
        }
        activeClients.clear();
        qDebug() << "[SERVER] All connections closed. Waiting for new players...";
        qDebug() << "";
    });
}

void QuizServer::broadcastMessage(const QString& message) {
    for (const QuizClient& client : activeClients) {
        sendMessage(client.socket, message);
    }
}

void QuizServer::broadcastPlayerCount() {
    QString msg = "\n[LOBBY] Players: " + QString::number(activeClients.size()) + "/" + QString::number(MAX_CLIENTS) + "\n";
    broadcastMessage(msg);
}