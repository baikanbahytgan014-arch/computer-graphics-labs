from ctypes import CDLL, POINTER, byref, c_char_p, c_int, c_uint, c_ulong, c_void_p
from subprocess import Popen
from time import monotonic, sleep

x = CDLL('libX11.so.6')
xt = CDLL('libXtst.so.6')

def register(lib, name, res, *args):
    fn = getattr(lib, name)
    fn.restype = res
    fn.argtypes = args
    return fn

display = register(x,'XOpenDisplay', c_void_p, c_char_p)(None)
assert display
root = register(x,'XDefaultRootWindow', c_ulong, c_void_p)(display)
query = register(x,'XQueryTree', c_int, c_void_p, c_ulong, POINTER(c_ulong), POINTER(c_ulong),
                 POINTER(POINTER(c_ulong)), POINTER(c_uint))
fetch = register(x,'XFetchName', c_int, c_void_p, c_ulong, POINTER(c_char_p))
free = register(x,'XFree', c_int, c_void_p)
focus = register(x,'XSetInputFocus', c_int, c_void_p, c_ulong, c_int, c_ulong)
sync = register(x,'XSync', c_int, c_void_p, c_int)
symbol = register(x,'XStringToKeysym', c_ulong, c_char_p)
code = register(x,'XKeysymToKeycode', c_uint, c_void_p, c_ulong)
key = register(xt,'XTestFakeKeyEvent', c_int, c_void_p, c_uint, c_int, c_ulong)

def title(w):
    buf = c_char_p()
    if not fetch(display,w,byref(buf)):
        return ''
    value = (buf.value or b'').decode(errors='replace')
    free(buf)
    return value

def children(w):
    tree_root, parent, items, count = c_ulong(), c_ulong(), POINTER(c_ulong)(), c_uint()
    if not query(display,w,byref(tree_root),byref(parent),byref(items),byref(count)):
        return []
    found = [items[i] for i in range(count.value)]
    if items:
        free(items)
    return found

def find(w):
    for child in children(w):
        if title(child).startswith('Material Stand | B'):
            return child
        hit = find(child)
        if hit:
            return hit
    return None

def wait_until(fn, seconds=6):
    deadline = monotonic() + seconds
    while monotonic() < deadline:
        value = fn()
        if value:
            return value
        sleep(.08)
    raise RuntimeError('Expected application state was not found')

def press(name, duration=.06):
    keycode = code(display,symbol(name.encode()))
    keycode = keycode or {'b': 56, 'm': 58, 'n': 57, 'p': 33, 'space': 65, 'bracketright': 35, 'Escape': 9}[name]
    assert key(display,keycode,1,0)
    sync(display,0)
    sleep(duration)
    assert key(display,keycode,0,0)
    sync(display,0)

with Popen(['week14-srs/build/week14_srs']) as app:
    try:
        window = wait_until(lambda: find(root))
        focus(display,window,1,0)
        sync(display,0)
        for name, expected in [('b','B Phong'),('m','map off'),('n','attenuation off'),
                               ('p','P spotlight'),('space','paused')]:
            press(name)
            wait_until(lambda: expected in title(window))
            print(title(window),flush=True)
        press('bracketright',.5)
        wait_until(lambda: float(title(window).split('shininess x')[1].split()[0]) > 1.1)
        press('Escape')
        assert app.wait(timeout=5) == 0
    finally:
        if app.poll() is None:
            app.terminate()

