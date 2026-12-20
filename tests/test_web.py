"""Run with py tests/test_web.py [path to app_server.exe] from a Windows build."""
import contextlib
import json
from pathlib import Path
import shutil
import socket
import struct
import subprocess
import sys
import tempfile
import time
import urllib.parse
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
EXE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "app_server.exe"


@contextlib.contextmanager
def server(folder):
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]

    def api(endpoint, **values):
        data = urllib.parse.urlencode(values).encode() if values else None
        with urllib.request.urlopen(f"http://127.0.0.1:{port}/api/{endpoint}", data, timeout=6) as response:
            result = json.load(response)
        assert not result.get("saveWarning"), result
        return result

    proc = subprocess.Popen([str(EXE), str(port)], cwd=folder, stdout=subprocess.DEVNULL)
    try:
        for _ in range(60):
            if proc.poll() is not None:
                raise RuntimeError("Server exited before accepting requests")
            try:
                with socket.create_connection(("127.0.0.1", port), 0.15):
                    break
            except OSError:
                time.sleep(0.05)
        yield api
    finally:
        proc.terminate()
        proc.wait(timeout=5)


def test_web(folder):
    data = folder / "data"
    data.mkdir()
    for path in (ROOT / "data").glob("*.csv"):
        shutil.copyfile(path, data / path.name)
    with server(folder) as api:
        state = api("state")
        assert state["waitlist"] and not any(w["is_vip"] for w in state["waitlist"])
        assert api("airport/update", airport_id="DAD", name="Đà Nẵng", city="Đà Nẵng")["ok"]
        assert not api("airport/delete", airport_id="HAN")["ok"]
        assert not api("dijkstra?origin=DAD&dest=PQC")["found"]
        assert not api("dijkstra?origin=HPH&dest=SGN")["found"]
        assert api("dijkstra?origin=HAN&dest=SGN")["totalCost"] == 1450000
        flight = dict(flight_id="ZZ1", route_id="RT009", origin="SGN", destination="PQC",
                      departure_time="2027-01-01 10:30", price=810000, total_seats=1, available_seats=1)
        assert api("flight/add", **flight)["ok"]
        flight["price"] = 800000
        assert api("flight/update", **flight)["ok"]
        path = api("dijkstra?origin=DAD&dest=PQC")
        assert path["totalCost"] == 1700000 and path["legs"] == 2
        assert path["path"][0]["city"] == "Đà Nẵng"

        ticket = api("booking/create", flight_id="ZZ1", passenger_id="PAX001", seat="1A")["booking_id"]
        assert not api("dijkstra?origin=DAD&dest=PQC")["found"]
        assert not api("flight/update", **flight)["ok"]
        for passenger, vip, rank in [("PAX002", "false", 1), ("PAX003", "true", 1), ("PAX004", "true", 2)]:
            res = api("booking/create", flight_id="ZZ1", passenger_id=passenger, is_vip=vip)
            assert res["position"] == rank and res["waitlisted"]
        assert not api("booking/create", flight_id="ZZ1", passenger_id="PAX003")["ok"]
        for fmt in ["csv", "binary"]:
            assert api("file/save", format=fmt)["ok"]
            assert api("file/load", format=fmt)["ok"]
            wait = [w for w in api("state")["waitlist"] if w["flight_id"] == "ZZ1"]
            assert [(w["is_vip"], w["position"]) for w in wait] == [(True, 2), (True, 3), (False, 1)]
        cancel = api("booking/cancel", booking_id=ticket)
        assert cancel["new_passenger_id"] == "PAX003"
        assert not api("booking/undo", check=1)["ok"]
        assert api("booking/cancel", booking_id="BK001")["ok"]
        resale = api("booking/create", flight_id="VN101", passenger_id="PAX006", seat="01A")
        assert resale["ok"] and not api("booking/undo", check=1)["ok"]
        before = api("state")
        for filename, fmt in [("bookings.bin", "binary"), ("waitlist.csv", "csv")]:
            f = data / filename
            raw = f.read_bytes()
            f.write_bytes(b"BAD!" + raw[4:])
            assert not api("file/load", format=fmt)["ok"]
            assert api("state") == before
            f.write_bytes(raw)

    with server(folder) as api:
        restored = api("state")
        assert len(restored["bookings"]) == len(before["bookings"])
        seats = [(b["flight_id"], b["seat"]) for b in restored["bookings"] if b["status"] == "BOOKED"]
        assert len(seats) == len(set(seats))
        assert api("booking/lookup?id=" + resale["booking_id"])["booking"]["status"] == "BOOKED"
        # Replace only the WAIT export with a legacy 48-byte record.
        row = struct.pack("<12s12si20s", b"ZZ1", b"PAX002", 1, b"2026-11-20 09:00")
        (data / "waitlist.bin").write_bytes(struct.pack("<4sii", b"WAIT", len(row), 1) + row)
        assert api("file/load", format="binary")["ok"]
        assert api("state")["waitlist"][0]["is_vip"] is False


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as temp:
        test_web(Path(temp))
    print("Web integration checks passed")
