"""Decode the simulated QR image using the optional system libzbar."""
from ctypes import CDLL, c_int, c_ulong, c_uint, c_void_p, c_char_p, create_string_buffer
from ctypes.util import find_library
from pathlib import Path

name = find_library('zbar')
if not name:
    print('Skipping QR decode (libzbar missing)')
    raise SystemExit
lib = CDLL(name)
def func(name, result, *args):
    f = getattr(lib, 'zbar_' + name)
    f.restype = result
    f.argtypes = args
    return f

ptr = c_void_p
scanner = func('image_scanner_create', ptr)()
image = func('image_create', ptr)()
gray = create_string_buffer(Path('build-sim/qr.ppm').read_bytes().split(b'\n', 3)[3][1::3])
func('image_set_format', None, ptr, c_ulong)(image, int.from_bytes(b'Y800', 'little'))
func('image_set_size', None, ptr, c_uint, c_uint)(image, 410, 502)
func('image_set_data', None, ptr, ptr, c_ulong, ptr)(image, gray, 410*502, None)
assert func('scan_image', c_int, ptr, ptr)(scanner, image) == 1
symbol = func('image_first_symbol', ptr, ptr)(image)
assert func('symbol_get_data', c_char_p, ptr)(symbol) == b'http://192.168.100.123/'
func('image_destroy', None, ptr)(image)
func('image_scanner_destroy', None, ptr)(scanner)
print('QR scan matches the displayed test address')
