"""Exercise the instruction forms used by the original league table and its neighbours."""
from pathlib import Path
import sys
import unittest

from capstone import CS_ARCH_X86, CS_MODE_32, Cs

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools/recomp"))
from translate import FunctionWriter


class LeagueTableRelocationTests(unittest.TestCase):
    def translate(self, encoding, address):
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        instruction, = decoder.disasm(bytes.fromhex(encoding), address)
        writer = FunctionWriter(None, None, None)
        self.assertTrue(writer.insn(instruction))
        return "\n".join(writer.out)

    def test_table_builder_and_native_iteration(self):
        self.assertIn("edi = 0x60000080u", self.translate("bf603db600", 0x6671F1))
        self.assertIn("t1 = 0x60000a58u", self.translate("81f93847b600", 0x6695E8))
        self.assertIn("60000094u", self.translate("b8743db600", 0x669149))
        self.assertIn("ecx = 0x276u", self.translate("b976020000", 0x6671EA))

    def test_sorter_storage_moves_but_sort_mode_stays(self):
        self.assertIn("ecx = 0x60013000u", self.translate("b9383db600", 0x66A0C2))
        self.assertIn("t0 = 0x60013000u", self.translate("68383db600", 0x66A0DD))
        self.assertIn("0xb63d5cu", self.translate("a35c3db600", 0x66A0E2))
        self.assertIn("t0 = 0x23u", self.translate("6a23", 0x66A0DB))

    def test_fixture_type_count_keeps_original_address(self):
        self.assertIn("0xb64738u", self.translate("88153847b600", 0x669143))


if __name__ == "__main__":
    unittest.main()
