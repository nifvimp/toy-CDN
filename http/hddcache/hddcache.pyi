from typing import *

def cacheGet(key: str) -> Optional[bytes]:
    ...

def cachePut(key: str, data: bytes) -> None:
    ...

def cachePop(key: str) -> None:
    ...
