"""The state of the rules, as C has it: world_t of src/rules/rules.h, in its order."""
import ctypes as C
import warnings

warnings.simplefilter('ignore', DeprecationWarning)
u8, u16 = C.c_uint8, C.c_uint16
# the name, its type, and where the original has it
WORLD = [
    ('score', u16, 0x5EC9), ('best', u16, None), ('score_add', u8, 0x5ECB), ('look', u8, 0x5ECC), ('tick', u8, 0x5ECD),
    ('held', u8, 0x5ECF), ('chance', u8, 0x5ED0), ('x', u8, 0x5ED2), ('y', u8, 0x5ED3), ('bomb', u8, 0x5ED6),
    ('name_left', u8, 0x5EDE), ('open', u8, 0x5EDF), ('room', u8, 0x5EE0), ('group', u8, 0x5EE1), ('shield', u8, 0x5EE4),
    ('triple', u8, 0x5EE5), ('wave', u16, 0x5EE6), ('wave_n', u8, 0x5EE8), ('alive', u8, 0x5EE9), ('dx', u8, 0x5EEA),
    ('dy', u8, 0x5EEB), ('spray', u8, 0x5EEC), ('gifts', u8, 0x5EEE), ('cleared', u8, 0x5EEF), ('arena3', u8, 0x5EF1),
    ('lives', u8, 0x5EF2), ('hurt', u8, 0x5EF3), ('second', u8, 0x5EF4), ('dead', u8, 0x5EF5), ('column', u8, 0x5EF6),
    ('fired', u8, 0x5EF8), ('again', u8, 0x5EFC), ('walks_in', u8, 0x5EFD), ('edge', u8, None), ('limit', u8, 0xC365),
    ('seed', u16, 0xCE80), ('head_x', u8, 0x842F), ('head_y', u8, 0x8430), ('cobra', u16, 0x8431), ('cobra_start', u16, 0x8433),
    ('won', u8 * 10, None), ('gone', u8, None), ('name_now', u8, None), ('flash', u8, None), ('spin', u8, 0x5EED), ('man', u8, None)]


class World(C.Structure):
    _pack_ = 1
    _fields_ = [(n, t) for n, t, _ in WORLD]
