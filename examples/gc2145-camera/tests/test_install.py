"""Model the esptool calls without a serial port."""
import contextlib
import io
from pathlib import Path
import tempfile
import unittest
from install_app import install, digest


class Install(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.backup = self.root / "backup"
        self.table = self.root / "partition_table/partition-table.bin"
        self.table.parent.mkdir()
        self.table.write_bytes(b"layout")
        self.app = self.root / "sprout_camera.bin"
        self.app.write_bytes(b"new")
        (self.root / "SHA256SUMS").write_text(
            f"{digest(self.app)}  sprout_camera.bin\n{digest(self.table)}  partition_table/partition-table.bin\n")
        self.calls = []
        self.secure = False
        self.layout = b"layout"

    def run_command(self, op, *args):
        self.calls.append(op)
        if op == "get_security_info":
            return "Secure Boot: Enabled" if self.secure else "Secure Boot: Disabled\nFlash Encryption: Disabled"
        if op == "read_flash":
            addr, length, dst = args
            if addr == "0x8000":
                dst.write_bytes(self.layout)
            else:
                self.assertEqual((addr, length), ("0x10000", "0x300000"))
                data = bytearray(0x300000)
                data[0] = 0xe9
                data[80:93] = b"sprout_camera"
                dst.write_bytes(data)
        if op == "write_flash":
            self.assertEqual(args, ("0x10000", self.app))
            self.assertTrue((self.backup / "SHA256SUMS").exists())

    def test_order(self):
        with contextlib.redirect_stdout(io.StringIO()):
            install(self.root, self.backup, self.run_command)
        self.assertEqual(self.calls, ["get_security_info", "read_flash", "read_flash",
                                      "verify_flash", "write_flash", "verify_flash"])
        self.assert_blocked()

    def assert_blocked(self):
        self.calls.clear()
        with self.assertRaises(SystemExit):
            install(self.root, self.backup, self.run_command)
        self.assertNotIn("write_flash", self.calls)

    def test_refusals(self):
        self.secure = True
        self.assert_blocked()
        self.secure = False
        self.layout = b"wrong"
        self.assert_blocked()
        self.app.write_bytes(b"modified")
        self.assert_blocked()
        self.assertFalse(self.calls)


if __name__ == "__main__":
    unittest.main()
