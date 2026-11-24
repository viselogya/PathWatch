"""Exercise the built PathWatch stack with an isolated agent, policy and USB folder."""
import argparse
from contextlib import contextmanager
import ctypes
from ctypes import wintypes
import hashlib
import json
import os
from pathlib import Path
from queue import Queue
import shutil
import socket
import statistics
import subprocess
import tempfile
import threading
import time
from urllib.error import HTTPError, URLError
from urllib.request import Request, urlopen

REPO = Path(__file__).resolve().parents[1]
BUILD = REPO / "Agent" / "x64" / "Release"
DEMO = REPO / "Agent" / "CopyDemo" / "x64" / "Release" / "CopyDemo.exe"
ERROR_WRITE_PROTECT = 19
HRESULT_WRITE_PROTECT = 0x80070000 | ERROR_WRITE_PROTECT


def wait_for(check, timeout=22):
    end = time.monotonic() + timeout
    while time.monotonic() < end:
        try:
            if value := check():
                return value
        except (OSError, URLError):
            pass
        time.sleep(0.2)
    raise AssertionError(f"Timed out: {check!r}")


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def stop(process):
    if process and process.poll() is None:
        process.terminate()
        process.wait(timeout=5)


def spawn(*args, **kwargs):
    return subprocess.Popen(args, creationflags=subprocess.CREATE_NO_WINDOW, **kwargs)


class Copier:
    def __init__(self, exe):
        self.process = spawn(exe, "--stdio", stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                             text=True, encoding="utf-8")
        self.lines = Queue()
        threading.Thread(target=self.read, daemon=True).start()
        assert self.lines.get(timeout=5) == "ready"

    def read(self):
        for line in self.process.stdout:
            self.lines.put(line.strip())

    def call(self, source, destination):
        self.process.stdin.write(f"{source}\n{destination}\n")
        self.process.stdin.flush()
        return tuple(map(int, self.lines.get(timeout=15).split()))

    def close(self):
        if self.process.poll() is None:
            self.process.stdin.close()
            try:
                self.process.wait(timeout=3)
            finally:
                stop(self.process)


@contextmanager
def alternate_letter(volume):
    """Temporarily create a new per-session DOS alias, preserving existing drive assignments."""
    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    query = kernel.QueryDosDeviceW
    query.argtypes = [wintypes.LPCWSTR, wintypes.LPWSTR, wintypes.DWORD]
    query.restype = wintypes.DWORD
    define = kernel.DefineDosDeviceW
    define.argtypes = [wintypes.DWORD, wintypes.LPCWSTR, wintypes.LPCWSTR]
    define.restype = wintypes.BOOL
    target = ctypes.create_unicode_buffer(32768)
    if not query(volume.drive, target, len(target)):
        yield None
        return
    # Map the same NT device to a free letter without broadcasting a device change.
    spare = ctypes.create_unicode_buffer(32768)
    for letter in "ZYXWVUTSRQPONMLKJIHGF":
        name = letter + ":"
        if name == volume.drive or query(name, spare, len(spare)) or ctypes.get_last_error() != 2:
            continue
        if define(0x1 | 0x8, name, target.value):
            try:
                alias = Path(name + "\\")
                yield alias if alias.exists() else None
            finally:
                if not define(0x1 | 0x2 | 0x4 | 0x8, name, target.value):
                    raise OSError(f"Could not remove temporary alias {name}")
            return
    yield None


def accept(usb_root, root, verify_browser):
    server_log = root / "server.log"
    agent_log = root / "agent.log"
    agent = server = copier = baseline = playwright = browser = page = None
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    env = dict(os.environ, PORT=str(port), PATHWATCH_POLICY_FILE=str(root / "policy.json"))

    def start_server():
        with server_log.open("ab") as log:
            return spawn("node", REPO / "PathWatch" / "server" / "dist" / "index.js",
                         stdout=log, stderr=subprocess.STDOUT, env=env)

    def start_agent():
        with agent_log.open("ab") as log:
            return spawn(root / "Agent.exe", cwd=root, stdout=log, stderr=subprocess.STDOUT)

    def api(path, payload=None, method="GET", expected=200):
        body = None if payload is None else json.dumps(payload).encode()
        request = Request(f"http://127.0.0.1:{port}{path}", body,
                          {"Content-Type": "application/json"}, method=method)
        try:
            with urlopen(request, timeout=3) as response:
                assert response.status == expected
                data = response.read()
        except HTTPError as error:
            assert error.code == expected, (error.code, error.read())
            return None
        return json.loads(data) if data else None

    def policy():
        return api("/api/v1/policy")

    def save(rules, expected=200, revision=None):
        return api("/api/v1/copy-rules",
                   {"copy_rules": rules, "expected_revision": policy()["revision"] if revision is None else revision},
                   "PUT", expected)

    def confirmed(revision):
        return any(p["pid"] == copier.process.pid and p["revision"] == revision
                   for a in api("/api/v1/policy-status") if a["agent_id"] == root.name
                   for p in a["processes"])

    def blocked_events():
        return api("/api/events?operation=copyblocked&pageSize=200")["items"]

    def check_block(source, destination, rule, revision, previous_hash=None, *, command="",
                    error=ERROR_WRITE_PROTECT):
        result, _ = copier.call(f"{command}{source}", destination)
        assert result == error, (command, source, destination, result)
        assert (not destination.exists()) if previous_hash is None else sha(destination) == previous_hash
        matching = wait_for(lambda: [ev for ev in blocked_events()
                            if ev["copyBlock"]["destinationPath"] == str(destination)])
        assert len(matching) == 1, matching
        event = matching[0]
        block = event["copyBlock"]
        assert event["agentInstanceId"] == root.name
        assert event["pid"] == copier.process.pid and event["processName"].lower() == "copydemo.exe"
        assert event["filePath"] == str(source) and block["ruleId"] == rule["id"]
        assert block["ruleName"] == rule["name"] and block["policyRevision"] == str(revision)
        assert block["attemptedAt"] and event["receivedAt"]
        print("PASS blocked", source.parent.name, destination.name, rule["name"], flush=True)

    def check_copy(source, destination):
        assert copier.call(source, destination)[0] == 0, (source, destination)
        assert sha(source) == sha(destination)
        print("PASS copied", source.parent.name, destination.name, flush=True)

    for filename in ("Agent.exe", "FileSystemHook.dll"):
        shutil.copy2(BUILD / filename, root / filename)
    shutil.copy2(DEMO, root / "CopyDemo.exe")
    shutil.copy2(DEMO, root / "BaselineCopy.exe")
    config = json.loads((REPO / "Agent" / "config" / "agent_config.json").read_text(encoding="utf-8"))
    config["agent_instance_id"] = root.name
    config["injection"]["hook_dll"] = str(root / "FileSystemHook.dll")
    config["policy"]["poll_interval_sec"] = 1
    for section in ("policy", "remote_ingest"):
        config[section]["port"] = port
    (root / "config").mkdir()
    (root / "config" / "agent_config.json").write_text(json.dumps(config), encoding="utf-8")
    protected = root / "Закрыто" / "Отчёт.txt"
    nested = protected.parent / "2026" / "Подпапка.txt"
    ordinary = root / "Общие" / "Чтение.txt"
    similar = root / "Закрыто-архив" / "Архив.txt"
    for source in (protected, nested, ordinary, similar):
        source.parent.mkdir(parents=True, exist_ok=True)
        source.write_text(source.name, encoding="utf-8")

    try:
        server = start_server()
        wait_for(policy)
        if verify_browser:
            from playwright.sync_api import sync_playwright
            playwright = sync_playwright().start()
            browser = playwright.chromium.launch(headless=True)
            page = browser.new_page()
            page.goto(f"http://127.0.0.1:{port}/")
            page.get_by_role("button", name="Monitoring targets").click()
            page.locator("textarea").fill("CopyDemo.exe")
            with page.expect_response(lambda response: response.request.method == "PUT" and
                                      response.url.endswith("/api/v1/policy")) as response:
                page.get_by_role("button", name="Save", exact=True).click()
            config = response.value.json()
            page.get_by_role("button", name="Close", exact=True).last.click()
        else:
            config = api("/api/v1/policy", {"target_processes": ["CopyDemo.exe"]}, "PUT")
        copier = Copier(root / "CopyDemo.exe")
        agent = start_agent()
        wait_for(lambda: confirmed(config["revision"]))
        check_copy(protected, usb_root / "before-rule.txt")
        check_copy(ordinary, usb_root / "before-rule-ordinary.txt")

        primary = {"name": "Запрет на съёмный накопитель", "process": "copydemo.exe",
                   "source_folder": str(protected.parent), "destination": "removable", "enabled": True}
        negative = {**primary, "source_folder": r"relative\folder"}
        save([negative], expected=400)
        specific = {**primary, "name": "Подпапка", "source_folder": str(nested.parent)}
        if page:
            page.get_by_role("button", name="Правила копирования").click()
            for draft in (primary, specific):
                page.get_by_role("button", name="Создать правило").click()
                page.get_by_label("Название").fill(draft["name"])
                page.get_by_label("Папка-источник").fill(draft["source_folder"])
                with page.expect_response(lambda response: response.request.method == "PUT" and
                                          response.url.endswith("/api/v1/copy-rules")) as response:
                    page.get_by_role("button", name="Сохранить", exact=True).click()
                assert response.value.ok, response.value.text()
            active = response.value.json()
        else:
            active = save([primary, specific])
        primary, specific = active["copy_rules"]
        revision = active["revision"]
        save(active["copy_rules"], expected=409, revision=revision - 1)
        api("/api/v1/policy", {"target_processes": []}, "PUT", 409)
        assert policy() == active
        wait_for(lambda: confirmed(revision))

        if page:
            page.get_by_text("copydemo.exe (PID", exact=False).filter(has_text="Применено").wait_for()
            page.get_by_role("button", name="Закрыть", exact=True).last.click()
        check_block(protected, usb_root / "blocked.txt", primary, revision)
        if page:
            page.get_by_label("Operation").select_option("copyblocked")
            page.get_by_role("row").filter(has_text=str(protected)).get_by_role("button").first.click()
            page.get_by_text(str(usb_root / "blocked.txt"), exact=True).wait_for()
            page.get_by_text(primary["name"], exact=True).wait_for()
            page.get_by_role("button", name="Close", exact=True).click()
            print("PASS browser rule creation, confirmation, journal filter and detail", flush=True)
        check_block(nested, usb_root / "nested.txt", specific, revision)
        existing = usb_root / "existing.txt"
        existing.write_bytes(b"pre-existing content")
        check_block(protected, existing, primary, revision, sha(existing))
        check_copy(ordinary, usb_root / "ordinary.txt")
        check_copy(similar, usb_root / "similar.txt")
        check_copy(protected, root / "local.txt")

        for command, api_name, error in ((":copyex:", "CopyFileExW", ERROR_WRITE_PROTECT),
                                         (":copy2:", "CopyFile2", HRESULT_WRITE_PROTECT)):
            check_block(protected, usb_root / f"{api_name}-blocked.txt", primary, revision,
                        command=command, error=error)
            destination = usb_root / f"{api_name}-allowed.txt"
            assert copier.call(f"{command}{ordinary}", destination)[0] == 0
            assert sha(destination) == sha(ordinary)
            print("PASS return value and allowed copy for", api_name, flush=True)

        shell_destination = usb_root / "shell-allowed.txt"
        assert copier.call(f":shell:{ordinary}", shell_destination)[0] == 0
        assert sha(shell_destination) == sha(ordinary)
        check_block(protected, usb_root / "shell-blocked.txt", primary, revision,
                    command=":shell:", error=HRESULT_WRITE_PROTECT)
        print("PASS Windows Shell IFileOperation", flush=True)

        with alternate_letter(usb_root) as alias:
            if alias:
                check_block(protected, alias / usb_root.name / "alternate.txt", primary, revision)
                print("PASS same volume via temporary alias", alias.drive, flush=True)
            else:
                print("SKIP alternate drive letter: no temporary alias available", flush=True)

        write_probe = root / "legacy-write.txt"
        assert copier.call(":write", write_probe)[0] == 0
        wait_for(lambda: {ev["operationName"] for ev in api("/api/events?pageSize=200")["items"]
                 if ev["filePath"].lower().removeprefix("\\\\?\\") == str(write_probe).lower()}
                 >= {"Create", "Write"})
        print("PASS legacy Create and Write events", flush=True)

        # Identical inputs and destination, both processes launched from identical binaries.
        baseline = Copier(root / "BaselineCopy.exe")
        outside_target = usb_root / "other-application.txt"
        assert baseline.call(protected, outside_target)[0] == 0 and sha(outside_target) == sha(protected)
        assert copier.call(protected, "relative-path.txt")[0] == 87
        print("PASS process scope and demo absolute-path validation", flush=True)
        benchmark_source = protected.parent / "benchmark.bin"
        benchmark_source.write_bytes(os.urandom(1024 * 1024))
        dest = root / "benchmark-copy.bin"
        hooked = []
        unhooked = []
        for repeat in range(35):
            for app, samples in ((baseline, unhooked), (copier, hooked)) if repeat % 2 else (
                                  (copier, hooked), (baseline, unhooked)):
                error, micros = app.call(benchmark_source, dest)
                assert error == 0
                if repeat >= 5:
                    samples.append(micros)
        assert sha(dest) == sha(benchmark_source)
        print(f"BENCH 1 MiB local, 30 per mode; median no hook {statistics.median(unhooked)} us, "
              f"with hook {statistics.median(hooked)} us", flush=True)

        # Agent outage while the server keeps its last confirmation for up to 15 seconds.
        stop(agent)
        agent = None
        offline = usb_root / "agent-offline.txt"
        assert copier.call(protected, offline)[0] == ERROR_WRITE_PROTECT and not offline.exists()
        wait_for(lambda: not api("/api/v1/policy-status"), timeout=20)
        print("PASS failover retains rule; stale confirmation expired", flush=True)
        agent = start_agent()
        wait_for(lambda: confirmed(revision))
        check_block(protected, usb_root / "agent-recovered.txt", primary, revision)

        stop(server)
        server = None
        offline = usb_root / "server-offline.txt"
        assert copier.call(protected, offline)[0] == ERROR_WRITE_PROTECT and not offline.exists()
        server = start_server()
        assert wait_for(policy) == active
        wait_for(lambda: confirmed(revision))
        print("PASS server restart kept policy and revision", flush=True)

        edited = save([{**primary, "name": "Правило после редактирования"}, specific])
        wait_for(lambda: confirmed(edited["revision"]))
        check_block(protected, usb_root / "edited.txt", edited["copy_rules"][0], edited["revision"])
        if page:
            page.get_by_role("button", name="Правила копирования").click()
            for rule in edited["copy_rules"]:
                item = page.locator(".copy-rule").filter(has_text=rule["name"])
                with page.expect_response(lambda response: response.request.method == "PUT" and
                                          response.url.endswith("/api/v1/copy-rules")) as response:
                    item.get_by_role("button", name="Отключить").click()
                assert response.value.ok, response.value.text()
                item.get_by_role("button", name="Включить").wait_for()
            disabled = response.value.json()
            page.get_by_text("copydemo.exe (PID", exact=False).filter(has_text="Применено").wait_for()
            print("PASS browser rule toggle and confirmation", flush=True)
        else:
            disabled = save([{**rule, "enabled": False} for rule in edited["copy_rules"]])
        wait_for(lambda: confirmed(disabled["revision"]))
        check_copy(protected, usb_root / "after-disable.txt")
        removed = save([])
        wait_for(lambda: confirmed(removed["revision"]))
        check_copy(nested, usb_root / "after-delete.txt")
        print("PASS application PID unchanged", copier.process.pid, flush=True)
    finally:
        if browser:
            browser.close()
        if playwright:
            playwright.stop()
        if baseline:
            baseline.close()
        if copier:
            copier.close()
        stop(agent)
        stop(server)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("usb", type=Path, metavar="DRIVE", help="removable drive root, e.g. E:/")
    parser.add_argument("--browser", action="store_true", help="verify the UI using Python Playwright")
    args = parser.parse_args()
    volume = args.usb.resolve()
    if volume != Path(volume.anchor) or ctypes.windll.kernel32.GetDriveTypeW(
            ctypes.c_wchar_p(str(volume))) != 2:
        parser.error("DRIVE must be the root of a removable volume")
    root = Path(tempfile.mkdtemp(prefix="PathWatch-Acceptance-"))
    usb_root = volume / root.name
    usb_root.mkdir()
    print("Local artifacts", root, "\nUSB artifacts", usb_root, flush=True)
    accept(usb_root, root, args.browser)


if __name__ == "__main__":
    main()
