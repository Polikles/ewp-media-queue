"""Offline PYZ index tests for the pinned 3.14 archive format."""
import struct
import unittest

from portable_nested import pyz_index


def table(*rows):
    return b'PYZ\0+\x0e\r\n' + struct.pack('!I', 19) + bytes(5) + b'ab[' + struct.pack('<i', len(rows)) + b''.join(rows)


def row(name=b'a', start=17, kind=b'i\0\0\0\0'):
    return b')\x02\xfa\x01' + name + b')\x03' + kind + struct.pack('<cici', b'i', start, b'i', 1)


class IndexTests(unittest.TestCase):
    def test_literal_and_reference(self):
        rows = pyz_index(table(row(kind=b'\xe9' + bytes(4)), row(b'b', 18, b'r\x01\0\0\0')))
        self.assertEqual(list(rows), ['a', 'b'])
        self.assertEqual(rows['b']['kind'], 0)

    def test_invalid_layout(self):
        valid = table(row(), row(b'b', 18))
        for sample in (valid[:-1], valid + b'!', valid[:11], table(), table(row()),
                       table(row(), row(start=18)), table(row(), row(b'b', 17)),
                       table(row(), row(b'b', 19)), table(row(), row(b'b', 18, b'r' + bytes(4))),
                       table(row(), row(b'b', 18, b'c' + bytes(4)))):
            with self.subTest(data=sample), self.assertRaises(ValueError):
                pyz_index(sample)


if __name__ == '__main__':
    unittest.main()
