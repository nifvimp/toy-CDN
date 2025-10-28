from setuptools import setup, find_packages, Extension
import os, platform

setup(
    name='hddcache',
    version='0.1.0',
    packages=find_packages(),
    classifiers=[
        'Natural Language :: English',
        'Programming Language :: Python :: 3 :: Only',
        'Programming Language :: Python :: Implementation :: CPython',
    ],
    ext_modules=[
       Extension('hddcache.hddcache',
                 [f'hddcache/{file}' for file in os.listdir('hddcache') if file.endswith(".c")],
                 extra_compile_args=['-DLRU'],
                 ),
    ]
)
