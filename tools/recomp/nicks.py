"""Checked conditional ports of Nick's Patcher, never runtime x86 byte writes.

Sites were decoded against the trusted original 3.9.68 image. JSON records the
original instruction signature and upstream patch name. Off takes the existing
Gold instruction path. The pregen alternatives share one selector.
"""
import json
from pathlib import Path

SITES = json.loads(Path(__file__).with_name("nicks_sites.json").read_text())
