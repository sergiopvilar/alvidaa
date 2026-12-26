# Running the launcher server in Docker (NAS)

The Lane 1 server (`server/vidaa_server.py`) as a container for an always-on host such as a NAS. The image holds the server, the launcher pages and nothing private: the client certificate, the pairing tokens and `config.json` live in a data folder you mount at `/data`.

## What you need

- Docker with Compose on the NAS. No clone is needed: the image is published to the GitHub Container Registry by the [`docker` workflow](../../.github/workflows/docker.yml), for `amd64` and `arm64`.
- The TV's LAN IP (reserve it on the router; the lease moves) and its Wi-Fi MAC.
- The 2024 client certificate, `vidaa_cert.pem` and `vidaa_key.pem`. The [README](../../README.md#quickstart--the-launcher) shows how to extract them; if you already run the server elsewhere, copy them from its `server/keys/`.

## Start it

Create a folder on the NAS, put the certificate in `data/keys/` inside it, and save this as `docker-compose.yml` next to `data/` (or paste it into the NAS's stack/project UI):

```yaml
services:
  alvidaa:
    image: ghcr.io/sergiopvilar/alvidaa:latest
    container_name: alvidaa
    restart: unless-stopped
    environment:
      HISENSE_HOST: "192.168.0.11"        # the TV's LAN IP
      TV_MAC: "AA:BB:CC:DD:EE:FF"         # the TV's Wi-Fi MAC (used by `pair`)
    ports:
      - "8765:8765"
    volumes:
      - ./data:/data
```

```sh
docker compose up -d
```

The image name follows the repository that built it: a fork publishes `ghcr.io/<owner>/alvidaa`.

**If the pull is refused:** a package published from a personal account starts private. Either make it public once (GitHub → your profile → Packages → `alvidaa` → Package settings → Change visibility), or log in on the NAS with a token that has `read:packages`:

```sh
docker login ghcr.io -u <github-user>
```

On the first run the container has no tokens, so it does not contact the TV. It logs that it is waiting and stays up:

```
alvidaa: not paired with the TV yet (no tokens.json in /data/keys).
alvidaa: open a console in this container and run:  pair
```

### Building it yourself

In a clone, the repo's own [`docker-compose.yml`](../../docker-compose.yml) reads `TV_IP` and `TV_MAC` from `.env` and can build locally:

```sh
cp .env.example .env          # then edit it
docker compose up -d --build
```

## Pair (in the container's console)

Open a terminal in the container, from the NAS's Docker UI or with `docker exec -it alvidaa sh`, and run:

```sh
pair
```

The TV shows a 4-digit PIN; type it and press Enter within about 30 seconds. From the NAS shell the same thing is one line:

```sh
docker exec -it alvidaa pair
```

| Command | What it does |
| --- | --- |
| `pair` | Triggers the PIN dialog on the TV and waits for you to type the code. |
| `pair --status` | Says whether `tokens.json` exists. Does not contact the TV. |

`pair` writes `/data/keys/tokens.json` and the server starts within a few seconds; follow it with `docker logs -f alvidaa`. Tokens refresh on their own, so pairing is a one-time step unless the TV forgets the client.

To pair again later, run `pair` again. It pauses the server first, because the TV allows one MQTT session per identity, and the server resumes when it finishes. A failed attempt keeps the previous tokens.

## Point the TV at the NAS

The TV's "Home" app holds the server's address. After the container is serving, open `http://<nas-ip>:8765/?setup` in the TV browser, choose the install tile, then restart the TV. The same app id overwrites the old entry. See the host-move rules in [DEPLOY.md](DEPLOY.md).

## The data folder

| Path in `/data` | What |
| --- | --- |
| `keys/vidaa_cert.pem`, `keys/vidaa_key.pem` | Client certificate. You provide these. |
| `keys/tokens.json` | Pairing tokens, written by `pair` and refreshed by the server. |
| `config.json` | Live config (`homeView`, `only`, `rename`, watcher). Seeded from the repo's `server/config.json` on first run; edit it in place afterwards. |
| `iconcache/` | Cached app icons. Safe to delete. |

Back up `keys/` and `config.json`. They are gitignored (`/data/`, `/.env`) and excluded from the image build.

## Moving from another host

1. **Stop the old server first.** Two servers with the same paired identity kick each other off the TV's broker.
2. Copy `server/keys/vidaa_cert.pem` and `vidaa_key.pem` into `data/keys/`. Copying `tokens.json` as well skips pairing, since the identity moves with it.
3. Copy `server/config.json` to `data/config.json` if you want to keep its settings.
4. Start the container, then re-point the TV as above.

## Updating

```sh
docker compose pull && docker compose up -d
```

A push to `main` that changes the server or the launcher pages publishes a new `latest`; each build is also tagged `sha-<commit>` if you want to pin one. Pages are baked into the image, so a page change reaches the TV only after the pull. `data/` is untouched.

## Notes

- The published port is the one the TV app uses. Change `ALVIDAA_PORT` before installing the app on the TV, not after.
- The container connects out to the TV on TCP 36669 and the TV connects in on the published port. Default bridge networking is enough; host networking is not needed.
- The image has no SSH client, so the root-only extras the server can drive over SSH (the Doom tile) do not work from the container.
