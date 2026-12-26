# alvidaa launcher server (Lane 1) for an always-on host such as a NAS.
#
#   docker compose up -d --build        # start (waits for pairing on first run)
#   docker exec -it alvidaa pair        # pair with the TV, typing the PIN it shows
#
# Nothing private is baked in: the client certificate, the pairing tokens and
# config.json live in the /data volume. See docs/launcher/DOCKER.md.
FROM python:3.12-slim

ENV PYTHONUNBUFFERED=1 \
    PYTHONDONTWRITEBYTECODE=1 \
    ALVIDAA_DATA=/data \
    PORT=8765

WORKDIR /app
COPY server/requirements.txt server/requirements.txt
RUN pip install --no-cache-dir -r server/requirements.txt

COPY server/vidaa_server.py server/pair.py server/
COPY server/config.json server/config.default.json
COPY launcher/ launcher/
COPY tools/homebrew/catalog.json tools/homebrew/catalog.json
COPY docker/entrypoint.sh /usr/local/bin/alvidaa-entrypoint
COPY docker/pair.sh /usr/local/bin/pair
RUN chmod +x /usr/local/bin/alvidaa-entrypoint /usr/local/bin/pair

VOLUME /data
EXPOSE 8765

# Healthy once the HTTP server answers; "unhealthy" before the first pairing.
HEALTHCHECK --interval=30s --timeout=5s --start-period=20s --retries=3 \
  CMD python -c "import os,urllib.request; urllib.request.urlopen('http://127.0.0.1:%s/icon.png' % os.environ.get('PORT','8765'), timeout=4)"

# Exec form with no init: the entrypoint traps SIGTERM itself and stops the server.
ENTRYPOINT ["alvidaa-entrypoint"]
