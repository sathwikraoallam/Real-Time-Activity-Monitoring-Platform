from functools import lru_cache

from pydantic_settings import BaseSettings, SettingsConfigDict


class Settings(BaseSettings):
    model_config = SettingsConfigDict(env_file=".env", extra="ignore")

    environment: str = "development"
    log_level: str = "INFO"
    api_host: str = "0.0.0.0"
    api_port: int = 8000

    database_url: str = "postgresql+asyncpg://monitor:monitor@localhost:5432/activity_monitor"
    database_pool_size: int = 10
    database_batch_size: int = 100
    database_batch_flush_ms: int = 500

    redis_url: str = "redis://localhost:6379/0"
    idempotency_ttl_seconds: int = 3600

    kafka_bootstrap_servers: str = ""
    kafka_topic_events: str = "activity.events"

    cpp_worker_threads: int = 4
    cpp_queue_capacity: int = 100000
    cpp_drop_policy: str = "drop_oldest"

    rate_limit_requests_per_second: int = 1000
    rate_limit_burst: int = 2000

    prometheus_port: int = 9091


@lru_cache
def get_settings() -> Settings:
    return Settings()
