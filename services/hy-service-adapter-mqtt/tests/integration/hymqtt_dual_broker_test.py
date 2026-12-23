"""Run the real Adapter against two independent local Mosquitto processes."""
import pathlib
import queue
import socket
import subprocess
import sys
import tempfile
import threading
import time


def start_broker(executable, directory, label):
    # No shared or production broker. Restrict anonymous test access to loopback.
    with socket.socket() as server:
        server.bind(("127.0.0.1", 0))
        port = server.getsockname()[1]
    config = directory / f"{label}.conf"
    config.write_text(
        f"listener {port} 127.0.0.1\nallow_anonymous true\npersistence false\n",
        encoding="utf-8",
    )
    log = directory / f"{label}.log"
    with log.open("w", encoding="utf-8") as output:
        process = subprocess.Popen(
            [executable, "-c", str(config), "-v"], stdout=output, stderr=subprocess.STDOUT
        )
    try:
        for _ in range(100):
            if process.poll() is not None:
                raise RuntimeError(log.read_text(encoding="utf-8", errors="replace"))
            try:
                with socket.create_connection(("127.0.0.1", port), timeout=0.1):
                    return process, port, log
            except OSError:
                time.sleep(0.05)
        raise RuntimeError(f"broker {label} not reachable")
    except BaseException:
        stop(process)
        raise


def stop(process):
    if process.poll() is not None:
        return
    process.terminate()
    try:
        process.wait(timeout=3)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait()


def run(adapter, mosquitto):
    with tempfile.TemporaryDirectory(prefix="huayan-mqtt-") as path:
        directory = pathlib.Path(path)
        brokers = []
        child = None
        try:
            brokers.append(start_broker(mosquitto, directory, "source-A"))
            brokers.append(start_broker(mosquitto, directory, "source-B"))
            assert brokers[0][1] != brokers[1][1]
            child = subprocess.Popen(
                [adapter, "--two-brokers", str(brokers[0][1]), str(brokers[1][1]), "--broker-loss"],
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            )
            messages = queue.Queue()

            def read_output():
                for line in child.stdout:
                    messages.put(line.rstrip())
                messages.put(None)

            reader = threading.Thread(target=read_output, daemon=True)
            reader.start()
            deadline = time.monotonic() + 20
            marker_received = False
            while True:
                line = messages.get(timeout=max(0.1, deadline - time.monotonic()))
                if line is None:
                    break
                print(line, flush=True)
                if line == "READY_FOR_BROKER_LOSS" and not marker_received:
                    marker_received = True
                    stop(brokers[0][0])
            if child.wait(timeout=3) or not marker_received:
                raise RuntimeError("real broker observation/loss test failed")
        finally:
            if child is not None:
                stop(child)
            for broker, _, log in brokers:
                stop(broker)
                print(f"{log.name}: {log.read_text(encoding='utf-8', errors='replace').splitlines()[-1:]}")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: hymqtt_dual_broker_test.py <test_mqtt_adapter> <mosquitto>")
    run(sys.argv[1], sys.argv[2])
