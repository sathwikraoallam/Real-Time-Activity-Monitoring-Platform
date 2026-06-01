import time

from app.config import get_settings


class TokenBucket:
    def __init__(self) -> None:
        settings = get_settings()
        self.rate = settings.rate_limit_requests_per_second
        self.burst = settings.rate_limit_burst
        self.tokens = float(self.burst)
        self.last = time.monotonic()

    def allow(self, tokens: float = 1.0) -> bool:
        now = time.monotonic()
        elapsed = now - self.last
        self.tokens = min(self.burst, self.tokens + elapsed * self.rate)
        self.last = now
        if self.tokens < tokens:
            return False
        self.tokens -= tokens
        return True


rate_limiter = TokenBucket()
