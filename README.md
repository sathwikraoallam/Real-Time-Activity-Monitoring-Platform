# Real-Time Activity Monitoring Platform

**See what your software is doing — as it happens.**

A full-stack observability platform that collects activity from many services (APIs, payments, auth, orders, etc.), processes it in real time, stores it safely, and shows you a live dashboard with charts, alerts, and health scores.

> **In simple terms:** Imagine a hospital monitor for your apps — it watches heart rate (traffic), blood pressure (latency), and alarms when something looks wrong (errors, spikes, silence).

---

## Table of contents

1. [The problem](#the-problem)
2. [The solution](#the-solution)
3. [Who is this for?](#who-is-this-for)
4. [System architecture](#system-architecture)
5. [How data flows (step by step)](#how-data-flows-step-by-step)
6. [Tech stack](#tech-stack)
7. [What you get in the dashboard](#what-you-get-in-the-dashboard)
8. [Quick setup](#quick-setup)
9. [Using the platform day to day](#using-the-platform-day-to-day)
10. [API reference](#api-reference)
11. [Event format (what to send)](#event-format-what-to-send)
12. [Project folder guide](#project-folder-guide)
13. [Troubleshooting](#troubleshooting)
14. [Advanced topics](#advanced-topics)
15. [License](#license)

---

## The problem

Modern applications are not one program — they are **many small services** talking to each other:

- An **API gateway** receives user requests  
- **Auth** checks login  
- **Orders** and **payments** handle business logic  
- **Notifications** send emails or push messages  

When something goes wrong, teams ask questions like:

| Question | Why it’s hard without a platform |
|----------|-----------------------------------|
| “Is the payments service slow right now?” | Data is scattered across logs on different servers |
| “How many errors happened in the last minute?” | Someone must grep logs manually |
| “Which service broke this user’s request?” | Requests cross many services — hard to follow |
| “Did traffic suddenly spike or drop?” | No single live view |
| “Can we export incidents for a report?” | Copy-paste from many tools |

**Core pain points:**

1. **No single live view** — You jump between log files, spreadsheets, and guesswork.  
2. **Too slow to detect issues** — By the time you notice, users already complained.  
3. **Hard to compare services** — “Is auth worse than orders?” needs manual work.  
4. **No standard event shape** — Every team logs differently.  
5. **Overload breaks tools** — Traffic bursts can overwhelm naive collectors.

---

## The solution

This platform gives you **one place** to:

1. **Collect** — Services send structured “events” (requests, logs, metrics, traces) over HTTP.  
2. **Process** — A high-speed engine computes throughput, error rate, latency (p50/p95/p99), and health scores in real time.  
3. **Store** — Events and summaries go into a time-series database (TimescaleDB) with automatic cleanup of old data.  
4. **Alert** — Rules fire when error rate is high, latency spikes, traffic jumps, or a service goes quiet.  
5. **Visualize** — A web dashboard shows live streams, charts, service map, and export to CSV/JSON.

**Analogy:**  
Your services are reporters sending short news updates. This platform is the **newsroom** that sorts, counts, flags breaking stories, and puts everything on a **live TV wall** you can watch and filter.

---

## Who is this for?

| Audience | How they use it |
|----------|-----------------|
| **Developers** | Debug slow requests, trace IDs across services, inspect raw payloads |
| **DevOps / SRE** | Watch health scores, alerts, throughput, export data |
| **Students / learners** | Study event-driven architecture, time-series DBs, real-time UIs |
| **Interview / portfolio** | Demo a production-style monitoring stack |

No PhD required — if you can run Docker and open a browser, you can run the demo.

---

## System architecture

High-level picture of all major parts:

```
                    ┌─────────────────────────────────────────────┐
                    │           YOUR APPLICATIONS                  │
                    │  (or the included load simulator script)     │
                    └─────────────────────┬───────────────────────┘
                                          │
                          HTTP POST events │  (JSON)
                                          ▼
┌─────────────────────────────────────────────────────────────────────────┐
│                         API LAYER (Python FastAPI)                       │
│  • Accept single or batch events                                         │
│  • Validate format, rate limits, duplicate prevention                    │
│  • Expose query, health, alerts, export APIs                             │
│  • WebSocket for live dashboard updates                                    │
└─────────────────────────────┬───────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────────────┐
│                    PROCESSING ENGINE (C++23 core)                        │
│  • Worker threads process events from a queue                              │
│  • Sliding windows: 10 sec, 1 min, 5 min, 1 hour                         │
│  • Metrics: throughput, errors, latency percentiles, health score        │
│  • Anomaly rules: thresholds, spikes, silence, deviation                 │
│  • Replay, backpressure, dead-letter queue for bad events                  │
└──────────────┬──────────────────────────────┬───────────────────────────┘
               │                              │
               ▼                              ▼
    ┌──────────────────┐          ┌──────────────────┐
    │  TimescaleDB     │          │  Redis           │
    │  (PostgreSQL)    │          │  cache / keys    │
    │  events, metrics │          │  idempotency     │
    │  alerts          │          │                  │
    └────────┬─────────┘          └──────────────────┘
             │
             │  live updates
             ▼
    ┌──────────────────┐
    │  React Dashboard │
    │  charts, filters │
    │  dark mode, CSV  │
    └──────────────────┘
```

### What each layer does (plain English)

| Layer | Role |
|-------|------|
| **Applications / simulator** | Produce events — real services or fake traffic for demos |
| **FastAPI (API)** | Front door: receives data, answers questions, pushes live updates |
| **C++ engine** | Heavy lifting: fast math, aggregations, alerts |
| **TimescaleDB** | Long-term memory: stores events and metric rollups over time |
| **Redis** | Short-term memory: “did we already see this idempotency key?” |
| **React dashboard** | Human-friendly screen: graphs, lists, filters |
| **Prometheus** (optional) | Monitors the monitor — health of the platform itself |

For deeper technical notes, see [docs/architecture.md](docs/architecture.md).

---

## How data flows (step by step)

1. A service (or the load simulator) sends a JSON event to `POST /api/v1/events`.  
2. The API checks the shape, rate limit, and optional **Idempotency-Key** (avoids counting duplicates).  
3. The event enters the **processing engine** queue.  
4. Workers update **per-service statistics** in time windows (10s, 1m, 5m, 1h).  
5. **Alert rules** run (e.g. “error rate above 5%” → fire alert).  
6. Batches are **saved to the database** when Postgres is available.  
7. The **dashboard** receives live updates over WebSocket and redraws charts.  
8. You **filter** by service, environment, severity, or trace ID and **export** CSV when needed.

---

## Tech stack

| Area | Technology | Why it’s used |
|------|------------|---------------|
| **Processing core** | C++23, CMake | Speed for high-throughput event handling |
| **API** | Python 3.11+, FastAPI | Easy REST/WebSocket APIs, great docs UI |
| **C++ ↔ Python** | pybind11 (optional) | Native speed when built; Python fallback if not |
| **Database** | PostgreSQL + TimescaleDB | Time-series storage, retention policies |
| **Cache** | Redis | Fast duplicate checks and coordination |
| **Message bus** | Kafka-compatible (in-memory in dev) | Optional streaming between components |
| **Frontend** | React, TypeScript, Vite | Modern interactive dashboard |
| **Charts** | Apache ECharts | Rich real-time graphs |
| **Metrics** | Prometheus | Platform self-monitoring |
| **Tracing fields** | OpenTelemetry-style `trace_id`, `span_id` | Follow one request across services |
| **Tests** | GoogleTest, pytest, Playwright | C++, API, and UI tests |
| **Deployment** | Docker Compose, Kubernetes (optional) | One-command local stack |

---

## What you get in the dashboard

Open **http://localhost:5173** after setup.

| Feature | What it shows |
|---------|----------------|
| **Live event stream** | Events as they arrive (newest first) |
| **Service health** | Score 0–100 and status: healthy / degraded / critical / silent |
| **Throughput chart** | Events per second per service |
| **Error rate chart** | Fraction of error/critical events |
| **Latency chart** | P99 latency in milliseconds |
| **Alert timeline** | When rules fired and why |
| **Service dependency map** | Which service talked to which (from trace data) |
| **Filters** | Service, environment, severity, event type, trace ID |
| **Pause / resume** | Freeze the live stream to read calmly |
| **Dark mode** | Easier on the eyes |
| **Debug panel** | Click an event → see full JSON |
| **Export CSV** | Download recent events for Excel or reports |

---

## Quick setup

### Option A — Docker (recommended)

**You need:** [Docker Desktop](https://www.docker.com/products/docker-desktop/) installed and running.

```bash
# 1. Go to the project folder
cd "/path/to/Real-Time Activity Monitoring Platform"

# 2. Copy environment template (optional but good practice)
cp .env.example .env

# 3. Start everything (first run downloads images — may take a few minutes)
docker compose up --build
```

**If Postgres failed before (old volume):** reset and try again:

```bash
docker compose down -v
docker compose up --build
```

When containers are healthy, open:

| What | URL |
|------|-----|
| **Dashboard** | http://localhost:5173 |
| **API documentation (try APIs in browser)** | http://localhost:8000/docs |
| **Health check** | http://localhost:8000/health |
| **Prometheus** | http://localhost:9090 |

**Generate demo traffic** (new terminal):

```bash
python3 scripts/load_simulator.py --url http://localhost:8000 --eps 50 --duration 120
```

Or continuous demo inside Docker:

```bash
docker compose --profile demo up simulator
```

**Stop everything:**

```bash
docker compose down
```

---

### Option B — Without Docker (developers)

**You need:** Python 3.11+, Node.js 20+. Postgres/Redis optional (API works in memory without them).

**Terminal 1 — API:**

```bash
cd python/api
python3 -m pip install -e .
PYTHONPATH=. python3 -m uvicorn app.main:app --reload --host 0.0.0.0 --port 8000
```

**Terminal 2 — Dashboard:**

```bash
cd web
npm install
npm run dev
```

Open http://localhost:5173 and http://localhost:8000/docs.

**Terminal 3 — Fake traffic (optional):**

```bash
python3 scripts/load_simulator.py --url http://localhost:8000 --eps 50
```

---

### Verify it works (30 seconds)

```bash
# Should return {"status":"ok",...}
curl http://localhost:8000/health

# Send one test event
curl -X POST http://localhost:8000/api/v1/events \
  -H "Content-Type: application/json" \
  -d '{
    "event_id": "my-first-event",
    "source_service": "demo-service",
    "timestamp": 1717000000000,
    "severity": "info",
    "event_type": "request",
    "latency_ms": 42
  }'

# Download CSV export
curl -o events.csv "http://localhost:8000/api/v1/export?format=csv"
```

Then refresh the dashboard — you should see activity.

---

## Using the platform day to day

### As an operator (watching the system)

1. Start Docker: `docker compose up -d`  
2. Open the dashboard: http://localhost:5173  
3. Run the simulator or point your apps at `http://localhost:8000/api/v1/events`  
4. Watch **Service Health** and **Alerts**  
5. Click an event in the stream to inspect details in the **Debug panel**  
6. Use **Export CSV** after generating traffic (empty export = no events ingested yet)

### As a developer (sending events from code)

Your service should `POST` JSON whenever something interesting happens (request finished, error, metric sample). Minimum useful fields:

- `event_id` — unique ID (UUID recommended)  
- `source_service` — e.g. `"payments-service"`  
- `timestamp` — Unix time in **milliseconds**  
- `severity` — `debug`, `info`, `warning`, `error`, `critical`  

Add `trace_id` to link related events across services.

### Understanding health score (simplified)

The engine combines:

- **Error rate** — more errors → lower score  
- **Latency** — very slow P99 → lower score  
- **Traffic** — complete silence can mean “service dead”  

Score near **100** ≈ healthy; below **50** ≈ investigate.

---

## API reference

Base URL when running locally: **`http://localhost:8000`**

Interactive docs: **http://localhost:8000/docs** (Swagger UI — click “Try it out”)

### Ingestion (send data)

| Endpoint | Method | Purpose |
|----------|--------|---------|
| `/api/v1/events` | `POST` | Send **one** event |
| `/api/v1/events/batch` | `POST` | Send up to **1000** events in one request |

**Headers (optional):**

| Header | Purpose |
|--------|---------|
| `Idempotency-Key: my-key-123` | Same key twice = second request ignored (no duplicate) |
| `Content-Type: application/json` | Required for JSON body |

**Success response (202 Accepted):**

```json
{
  "accepted": 1,
  "rejected": 0,
  "errors": []
}
```

**Rate limiting:** Too many requests → `429 Too Many Requests`.

---

### Query (read data)

| Endpoint | Method | Purpose |
|----------|--------|---------|
| `/api/v1/events` | `GET` | List recent events (filter by query params) |
| `/api/v1/health/services` | `GET` | Health score per service |
| `/api/v1/metrics/windows` | `GET` | Aggregated metrics (10s / 1m / 5m / 1h windows) |
| `/api/v1/alerts` | `GET` | Recent alerts |
| `/api/v1/export` | `GET` | Download events as **CSV** or **JSON** |

**Query parameters for `GET /api/v1/events`:**

| Parameter | Example | Meaning |
|-----------|---------|---------|
| `service` | `orders-service` | Filter by service name |
| `environment` | `prod` | Filter by environment |
| `severity` | `error` | Filter by severity |
| `event_type` | `request` | Filter by type |
| `trace_id` | `abc-123` | All events for one trace |
| `limit` | `100` | Max rows (1–1000) |

**Export parameters for `GET /api/v1/export`:**

| Parameter | Values | Meaning |
|-----------|--------|---------|
| `format` | `csv` or `json` | File type |
| `limit` | `1`–`10000` | Max events to export |

**Example:**

```bash
curl "http://localhost:8000/api/v1/export?format=csv&limit=500" -o events.csv
```

---

### Live dashboard

| Endpoint | Protocol | Purpose |
|----------|----------|---------|
| `/ws/dashboard` | WebSocket | Live stream of events, metrics, alerts |

**Client messages (JSON text):**

```json
{ "action": "pause" }
{ "action": "resume" }
{ "action": "ping" }
```

---

### Platform health

| Endpoint | Method | Purpose |
|----------|--------|---------|
| `/health` | `GET` | Is the API up? Engine queue stats |
| `/metrics` | `GET` | Prometheus metrics (for ops tools) |

---

### Replay (advanced)

| Endpoint | Method | Purpose |
|----------|--------|---------|
| `/api/v1/replay` | `POST` | Replay recorded events from a log file |

---

## Event format (what to send)

Every event is a JSON object. Think of it as a **standard report card** for one thing that happened.

### Required fields

| Field | Type | Example | Meaning |
|-------|------|---------|---------|
| `event_id` | string | `"evt-550e8400"` | Unique ID — never reuse for different happenings |
| `source_service` | string | `"orders-service"` | Which service sent this |
| `timestamp` | number or ISO date | `1717000000000` | When it happened (ms since 1970) |

### Recommended fields

| Field | Type | Example | Meaning |
|-------|------|---------|---------|
| `severity` | string | `"info"` | `debug`, `info`, `warning`, `error`, `critical` |
| `event_type` | string | `"request"` | Kind of event: request, log, metric, span, etc. |
| `environment` | string | `"prod"` | dev / staging / prod |
| `host_id` | string | `"host-7"` | Machine or pod name |
| `trace_id` | string | `"trace-abc"` | Tie together one user journey |
| `span_id` | string | `"span-1"` | Sub-step inside a trace |
| `latency_ms` | number | `125.5` | How long the operation took |
| `user_id` | string | `"user-42"` | Who triggered it (if known) |

### Optional nested data

| Field | Purpose |
|-------|---------|
| `attributes` | Key-value tags, e.g. `{"region": "us-east"}` |
| `metrics` | List of `{ "name", "value", "unit" }` samples |
| `log` | `{ "message", "level", "fields" }` for log-style events |

### Full example

```json
{
  "event_id": "evt-2024-05-29-001",
  "source_service": "payments-service",
  "host_id": "host-3",
  "environment": "prod",
  "event_type": "request",
  "severity": "info",
  "timestamp": 1717000000000,
  "trace_id": "trace-abc-123",
  "span_id": "span-7",
  "user_id": "user-99",
  "session_id": "sess-xyz",
  "request_id": "req-456",
  "latency_ms": 87.3,
  "attributes": {
    "region": "us-east",
    "version": "1.2.0"
  },
  "metrics": [
    { "name": "cpu_usage", "value": 45.2, "unit": "percent" }
  ],
  "log": {
    "message": "Payment authorized",
    "level": "info",
    "fields": { "amount": "49.99" }
  }
}
```

### Batch example

```json
{
  "events": [
    { "event_id": "e1", "source_service": "auth", "timestamp": 1717000000000, "severity": "info" },
    { "event_id": "e2", "source_service": "auth", "timestamp": 1717000001000, "severity": "error" }
  ]
}
```

Send to: `POST /api/v1/events/batch`

---

## Project folder guide

```
Real-Time Activity Monitoring Platform/
├── README.md                 ← You are here
├── docker-compose.yml        ← Start full stack with Docker
├── .env.example              ← Environment variables template
├── configs/                  ← Dev/prod settings and alert rules
├── cpp/                      ← High-speed C++ processing engine
├── python/api/               ← FastAPI application (main API)
├── web/                      ← React dashboard
├── migrations/               ← Database schema (TimescaleDB)
├── scripts/                  ← Load simulator, build script
├── proto/                    ← gRPC definitions (future use)
├── docker/                   ← Dockerfiles for API and web
├── docs/                     ← Extra architecture documentation
└── k8s/                      ← Kubernetes sample manifests
```

---

## Troubleshooting

| Problem | Likely cause | Fix |
|---------|--------------|-----|
| `docker: command not found` | Docker not installed | Install Docker Desktop, reopen terminal |
| `postgres exited (3)` | Bad DB migration on first run | `docker compose down -v` then `docker compose up --build` |
| Dashboard empty | No events sent yet | Run `scripts/load_simulator.py` or POST a test event |
| Export CSV empty | No ingested events | Send events first, then export |
| API not reachable | Containers not up | `docker compose ps` — api and web should be “Up” |
| Port already in use | Another app on 8000/5173 | Stop other apps or change ports in `docker-compose.yml` |
| Web shows “Offline” | API down or WebSocket blocked | Check http://localhost:8000/health |

**Useful commands:**

```bash
docker compose ps              # See what's running
docker compose logs api        # API errors
docker compose logs postgres   # Database errors
docker compose restart api     # Restart API only
```

---

## Advanced topics

| Topic | Where to learn more |
|-------|---------------------|
| C++ engine modules | [docs/architecture.md](docs/architecture.md) |
| Alert rule configuration | `configs/alert_rules.yaml` |
| Build C++ tests | `cmake -S . -B build && cmake --build build && ctest --test-dir build` |
| ClickHouse analytics | `docker compose --profile analytics up` |
| Kubernetes deploy | `k8s/deployment.yaml` |
| Deterministic replay | C++ `ReplayRecorder` / `ReplayPlayer` + `POST /api/v1/replay` |

**Production tips:**

- Use `CPP_DROP_POLICY=block` so overload slows producers instead of silently dropping data  
- Set real `KAFKA_BOOTSTRAP_SERVERS` for multi-node streaming  
- Never commit secrets in `.env` — use `.env.example` as a template only  

---

## License

MIT — free to use, modify, and learn from.

---

**Questions?** Start the stack, open the dashboard, run the simulator for two minutes, and explore. The best way to understand the project is to watch the live event stream while fake traffic flows in.
