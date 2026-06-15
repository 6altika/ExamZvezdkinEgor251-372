FROM debian:bookworm-slim

LABEL maintainer="Dev Team <dev@example.com>"

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    qt6-base-dev \
    libgl1 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /opt/quiz_app

COPY . .

RUN cmake . && make

EXPOSE 8080

CMD ["./Quizserver"]