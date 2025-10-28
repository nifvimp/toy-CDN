#!/usr/bin/env python3

import hddcache.hddcache as lru
import random
import string
import gzip

# Generate random 1MB strings
def generate_random_string(size=1024*1024):
    return ''.join(random.choices(string.ascii_letters + string.digits, k=size))

n = 32

# Generate 20MB of random content
random_content = [generate_random_string() for _ in range(n)]
content_names = [f"content{i}" for i in range(n)]

for i in range(n):
    lru.cachePut(content_names[i], gzip.compress(random_content[i].encode('ascii')))
    if i % 5 == 0:
        lru.cacheGet(content_names[0])
    if i % 10 == 0:
        lru.cacheGet(content_names[1])

for i in range(len(content_names)):
    name = content_names[i]
    raw_content = lru.cacheGet(name)
    content = gzip.decompress(raw_content).decode('ascii')
    if content:
        print(f"String '{name}' found in cache: {len(content)} -> {len(raw_content)}")
        if content != random_content[i]:
            print(f"Content does not match original for entry '{name}'"
                  f"\nOriginal:\n{random_content[i]}\n\nCorrupted:\n{content}\n")
    else:
        print(f"String '{name}' not found in cache")
