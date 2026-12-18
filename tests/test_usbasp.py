"""Exercise the upload script with no programmer or connected board."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class UploadTest(unittest.TestCase):
    def test_verified_retry(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as folder:
            tmp = Path(folder)
            script = tmp / 'upload_usbasp.sh'
            shutil.copy(root / script.name, script)
            (tmp / 'profiles').mkdir()
            (tmp / 'profiles/test.h').touch()
            (tmp / 'profiles/previous.h').touch()
            build = tmp / 'build/upload-usbasp'
            build.mkdir(parents=True)
            (build / 'arduino_sketch.ino.hex').touch()
            (build / 'profile').write_text('test')
            fqbn = script.read_text().split('FQBN="')[1].split('"')[0]
            (build / 'fqbn').write_text(fqbn)
            mock = tmp / 'arduino-cli'
            mock.write_text("""#!/bin/bash
echo "$*" >> calls
if [[ "$*" == *" -B 5 "* ]]; then exit "$FAST"; fi
exit "$SLOW"
""")
            mock.chmod(0o755)
            player = tmp / 'afplay'
            player.write_text('#!/bin/bash\necho "$1" >> sounds\nexit "$FAST"\n')
            player.chmod(0o755)
            sounds = tmp / 'sounds'
            state = tmp / '.usbasp-profile'
            for fast, slow, expected, periods in [
                (0, 0, 0, [5]),
                (1, 0, 0, [5, 10]),
                (1, 2, 2, [5, 10]),
                (130, 0, 130, [5]),
            ]:
                with self.subTest(fast=fast, slow=slow):
                    sounds.write_text('')
                    state.write_text('previous')
                    (tmp / 'calls').write_text('')
                    result = subprocess.run(
                        ['bash', script, '--no-compile'], cwd=tmp, capture_output=True,
                        env=dict(os.environ, PATH=f"{tmp}:/bin:/usr/bin",
                                 FAST=str(fast), SLOW=str(slow)))
                    self.assertEqual(result.returncode, expected, result.stderr)
                    self.assertEqual(sounds.read_text().splitlines(),
                                     [] if expected else ['/System/Library/Sounds/Glass.aiff'])
                    # Simulate unavailable audio on retry to exercise the fallback.
                    self.assertEqual(result.stdout.count(b'\a'), int(fast and not expected))
                    calls = (tmp / 'calls').read_text().splitlines()
                    self.assertEqual(len(calls), len(periods))
                    for call, period in zip(calls, periods):
                        self.assertIn(f'program.extra_params=-Pusb -B {period} ', call)
                        self.assertIn(' --verify ', call)
                    self.assertEqual(state.read_text().strip(), 'previous' if expected else 'test')


if __name__ == '__main__':
    unittest.main()
