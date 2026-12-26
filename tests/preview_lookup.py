"""Exercise the actual Tessera add-on's module lookup without connecting to HA."""
import asyncio
import json
import shutil
import tempfile
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import AsyncMock

import plugin_module
import plugins

ROOT = Path(__file__).resolve().parents[1]
ABI = json.loads((ROOT / "tessera/web/src/wasm/renderer.json").read_text())["plugin_abi"]
FOLDER = ROOT / "local/solcast_24h"
ENTRY = plugins.known.read_folder(FOLDER)
BODY = (FOLDER / ".preview/solcast_24h.wasm").read_bytes()
FILE = f"{ENTRY.id}-{ENTRY.version}-{ABI}.wasm"


async def check(source, root):
    if source == "folder":
        shutil.copytree(FOLDER, root / "tessera-plugins" / ENTRY.id)
    service = plugins.Plugins(SimpleNamespace(page_senders={}), root / "data", root / "esphome")
    # Keep all files in this test's temporary directory. Never fetch an index or use a real screen.
    service.refresh_published = AsyncMock(return_value=None)
    record = dict(id=ENTRY.id, version=ENTRY.version, source=source, state="active")
    if source != "folder":
        record.update(ref="a" * 40, repo="https://github.com/docpayce/tessera-solcast")
        installed = plugins.known.Entry(ENTRY.raw, ENTRY.translations, {}, source, "test",
                                        repo=record["repo"], ref=record["ref"])
        service.keep_snapshot(installed)
    service.store.put("test", record)
    if source != "folder":
        assert await service.modules_on("test", ABI) == []
        assert await service.module(ENTRY.id, ABI, "test") is None
        cache = root / "data/plugins/modules" / FILE
        cache.parent.mkdir(parents=True, exist_ok=True)
        cache.write_bytes(BODY)
    found = await service.modules_on("test", ABI)
    assert [(item["id"], item["version"]) for item in found] == [(ENTRY.id, ENTRY.version)], found
    assert await service.module(ENTRY.id, ABI, "test") == BODY
    assert await service.modules_on("test", "f" * 16) == []
    print(source, "OK", found[0]["url"])
    if source != "folder":
        cache.unlink()
        assert await service.modules_on("test", ABI) == []


if __name__ == "__main__":
    print(plugin_module.read(BODY))
    error = plugin_module.fits(BODY, ENTRY.id, ENTRY.version, ABI)
    if error:
        raise SystemExit(error)
    for source in ("branch", "link", "folder"):
        with tempfile.TemporaryDirectory() as work:
            asyncio.run(check(source, Path(work)))
    (ROOT / "module").mkdir(exist_ok=True)
    (ROOT / "module" / FILE).write_bytes(BODY)
