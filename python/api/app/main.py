import logging
from contextlib import asynccontextmanager

import structlog
from fastapi import FastAPI
from fastapi.middleware.cors import CORSMiddleware
from prometheus_client import CONTENT_TYPE_LATEST, generate_latest
from starlette.responses import Response

from app.config import get_settings
from app.routes import events, query
from app.services.database import init_db
from app.services.engine import engine_service
from app.websocket import dashboard

structlog.configure(
    processors=[
        structlog.processors.TimeStamper(fmt="iso"),
        structlog.processors.add_log_level,
        structlog.processors.JSONRenderer(),
    ]
)
logger = structlog.get_logger()
settings = get_settings()


@asynccontextmanager
async def lifespan(app: FastAPI):
    logger.info("starting_platform", environment=settings.environment)
    try:
        await init_db()
    except Exception:
        logger.warning("database_unavailable_using_memory")
    engine_service.start()
    yield
    engine_service.stop()
    logger.info("platform_stopped")


app = FastAPI(
    title="Real-Time Activity Monitoring Platform",
    version="1.0.0",
    lifespan=lifespan,
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

app.include_router(events.router)
app.include_router(query.router)
app.include_router(dashboard.router)


@app.get("/health")
async def health():
    stats = engine_service.stats()
    return {"status": "ok", "engine": stats.__dict__}


@app.get("/metrics")
async def metrics():
    return Response(generate_latest(), media_type=CONTENT_TYPE_LATEST)
