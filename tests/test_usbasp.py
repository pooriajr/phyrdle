"""Exercise the upload script with no programmer or connected board."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class UploadTest(unittest.TestCase):
    def test_verified_retry(self):
        self.check_uploads(verify=True)

    def test_no_verify_retry(self):
        self.check_uploads(verify=False)

    def check_uploads(self, verify):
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
if [[ "$*" == *" -B $STOP_AT "* ]]; then exit "$RESULT"; fi
exit 1
""")
            mock.chmod(0o755)
            player = tmp / 'afplay'
            player.write_text('#!/bin/bash\necho "$1" >> sounds\nexit "$AUDIO_STATUS"\n')
            player.chmod(0o755)
            sounds = tmp / 'sounds'
            state = tmp / '.usbasp-profile'
            command = ['bash', script, '--no-compile']
            if not verify:
                command.append('--no-verify')
            for expected, periods in [
                (0, [0.5]),
                (0, [0.5, 1]),
                (0, [0.5, 1, 5]),
                (0, [0.5, 1, 5, 10]),
                (2, [0.5, 1, 5, 10]),
                (130, [0.5]),
                (130, [0.5, 1]),
            ]:
                with self.subTest(expected=expected, periods=periods):
                    audio_failure = len(periods) > 1
                    sounds.write_text('')
                    state.write_text('previous')
                    (tmp / 'calls').write_text('')
                    result = subprocess.run(
                        command, cwd=tmp, capture_output=True,
                        env=dict(os.environ, PATH=f"{tmp}:/bin:/usr/bin",
                                 STOP_AT=str(periods[-1]), RESULT=str(expected),
                                 AUDIO_STATUS=str(int(audio_failure))))
                    self.assertEqual(result.returncode, expected, result.stderr)
                    self.assertEqual(sounds.read_text().splitlines(),
                                     [] if expected else ['/System/Library/Sounds/Glass.aiff'])
                    # Simulate unavailable audio on retry to exercise the fallback.
                    self.assertEqual(result.stdout.count(b'\a'), int(audio_failure and not expected))
                    calls = (tmp / 'calls').read_text().splitlines()
                    self.assertEqual(len(calls), len(periods))
                    for call, period in zip(calls, periods):
                        self.assertIn(f'program.extra_params=-Pusb -B {period} ', call)
                        self.assertEqual(' --verify ' in call, verify)
                        self.assertEqual(' --verify=false ' in call, not verify)
                    self.assertEqual(b'Upload verified' in result.stdout, verify and not expected)
                    self.assertEqual(b'completed without verification' in result.stdout,
                                     not verify and not expected)
                    self.assertEqual(state.read_text().strip(), 'previous' if expected else 'test')


if __name__ == '__main__':
    unittest.main()
