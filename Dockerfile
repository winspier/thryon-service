# ========================
# Runtime image
# ========================
FROM ghcr.io/userver-framework/ubuntu-22.04-userver-pg:latest AS runtime

RUN useradd -r -s /bin/false thryon

RUN mkdir -p /app/configs /app/migrations && chown -R thryon:thryon /app

COPY ./build/thryon /app/thryon
COPY ./configs /app/configs
COPY ./migrations /app/migrations
COPY ./docs /app/docs

RUN chown -R thryon:thryon /app

USER thryon
WORKDIR /app

EXPOSE 8080

HEALTHCHECK --interval=30s --timeout=10s --start-period=5s --retries=3 \
    CMD curl -f http://localhost:8080/health || exit 1

CMD ["./thryon", "--config", "configs/static-config.yaml"]

LABEL maintainer="Konstantin Koloskov <constintthe88k@yandex.ru>"
LABEL version="1.0.0"
LABEL description="Thryon Site Monitoring Service (C++ Userver + PostgreSQL + RabbitMQ)"
LABEL org.opencontainers.image.source="https://github.com/winspier/thryon"
