"""Runs the NEX in MAME from an SD card image, for the tests of this folder.

PINESY                 the emulator, MAME's tbblue with -- before its options
PINESY_HARNESS         the folder of pinesy-harness, which makes the card
PINESY_HARNESS_IMAGES  a folder for the card images, outside the project
SMASHTV_NEX            the NEX. Default: the release build. Its link map is in tmp/ beside it
"""
import os
import subprocess
import sys
import tempfile

TOP = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
ORIGINAL = 'Smash TV (Erbe).tzx'


def need(name, what):
    v = os.environ.get(name)
    if not v:
        raise SystemExit('set %s: %s' % (name, what))
    return v


def nex():
    return os.path.abspath(os.environ.get('SMASHTV_NEX', os.path.join(TOP, 'build', 'release', 'SmashTV.nex')))


def run(script, seconds, wall=100, extra=(), original=True, **env):
    """Starts the NEX like a player, from NextZXOS, with a Lua script that has the
    values of env as SMASHTV_*. Returns the output of MAME."""
    sys.path.insert(0, need('PINESY_HARNESS', 'the folder of pinesy-harness'))
    import mkimage
    e = dict(os.environ, SDL_VIDEODRIVER='dummy')
    e.update({'SMASHTV_' + k: str(v) for k, v in env.items()})
    e['SMASHTV_MAP'] = os.path.join(os.path.dirname(nex()), 'tmp', 'SmashTV.map')
    with tempfile.TemporaryDirectory(dir=need('PINESY_HARNESS_IMAGES', 'a folder for card images')) as d:
        card = os.path.join(d, 'sd.img')
        files = [(nex(), '/smash/SmashTV.nex')]
        if original:
            files.append((os.path.join(TOP, 'original', ORIGINAL), '/smash/' + ORIGINAL))
        mkimage.make_image(card, ['.cd "/smash"', '.nexload SmashTV.nex'], files)
        cmd = [need('PINESY', 'the emulator')] + ['--'] * ('pinesy' in os.path.basename(os.environ['PINESY']).lower())
        cmd += ['tbblue', '-hard1', card, '-video', 'none', '-sound', 'none', '-nothrottle', '-skip_gameinfo', '-noplugins',
                '-seconds_to_run', str(seconds), '-autoboot_script', script, '-autoboot_delay', '0', '-cfg_directory', d,
                '-nvram_directory', d, '-snapshot_directory', e.get('SMASHTV_SNAPS', d)] + list(extra)
        try:
            return subprocess.run(cmd, env=e, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=wall, text=True).stdout
        except subprocess.TimeoutExpired as x:
            return 'took over %d s\n%s' % (wall, x.stdout)
