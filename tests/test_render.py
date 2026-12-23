"""Offline session conversion and render tool verification."""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

from sfm_game import DIST, ROOT


MINIMAL_SESSION_DMX = """<!-- dmx encoding keyvalues2 1 format sfm_session 1 -->
"DmElement"
{
\t"id" "elementid" "11111111-1111-1111-1111-111111111111"
\t"name" "string" "session"
\t"activeClip" "element" "22222222-2222-2222-2222-222222222222"
}
"DmeFilmClip"
{
\t"id" "elementid" "22222222-2222-2222-2222-222222222222"
\t"name" "string" "sequence1"
\t"timeFrame" "element" "33333333-3333-3333-3333-333333333333"
}
"DmeTimeFrame"
{
\t"id" "elementid" "33333333-3333-3333-3333-333333333333"
\t"start" "time" "0.0000"
\t"duration" "time" "1.0000"
}
"""


class TestRenderTools(unittest.TestCase):
    def test_session_convert_upgrades_v1_to_v20(self):
        exe = DIST / "bin/sfm_session_convert.exe"
        self.assertTrue(exe.is_file(), f"Missing {exe}")

        with tempfile.TemporaryDirectory() as tmp:
            tmp_dir = Path(tmp)
            src_dmx = tmp_dir / "in.dmx"
            dst_dmx = tmp_dir / "out.dmx"
            src_dmx.write_text(MINIMAL_SESSION_DMX, encoding="utf-8")

            env = os.environ.copy()
            env["PATH"] = f"{(DIST / 'bin').resolve()};{env.get('PATH', '')}"
            res = subprocess.run(
                [str(exe), str(src_dmx), str(dst_dmx)],
                cwd=str(DIST / "bin"),
                env=env,
                capture_output=True,
                text=True,
                timeout=30,
            )
            self.assertEqual(res.returncode, 0, f"sfm_session_convert failed: {res.stderr}\n{res.stdout}")
            self.assertTrue(dst_dmx.is_file())
            raw = dst_dmx.read_bytes()
            self.assertIn(b"sfm_session 20", raw[:128])


if __name__ == "__main__":
    unittest.main()
