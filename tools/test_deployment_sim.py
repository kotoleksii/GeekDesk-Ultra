import unittest
from deployment_sim import *


class DeploymentTest(unittest.TestCase):
    loader = b'\xe9' + b'L' * 282447
    app = b'\xe9' + b'A' * 568607
    fs = b'F' * FS_BYTES

    def sim(self):
        return Simulation(self.loader, len(self.app), digest(self.app), digest(self.fs))

    def test_geometry(self):
        p = self.sim().plan
        self.assertEqual((p.loader_end,p.fs_stage,p.app_start),(282624,1552384,2576384))
        for free in (0,FS_BYTES,rounded(len(self.app))+FS_BYTES-1):
            with self.assertRaises(ValueError): plan(len(self.loader),len(self.app),FS_BYTES,free)

    def test_staging_interruptions(self):
        for cut in (0,1,138,139,140,388):
            s=self.sim(); old=bytes(s.ram[FS_START:])
            self.assertFalse(s.stage(self.app,self.fs,cut)); self.assertTrue(s.loader_intact())
            self.assertEqual(s.ram[FS_START:],old); self.assertFalse(s.copy_fs()); self.assertFalse(s.simulate_activation())
            self.assertTrue(s.stage(self.app,self.fs)); self.assertTrue(s.staged_matches())

    def test_wrong_payload(self):
        s=self.sim(); self.assertFalse(s.stage(self.app[:-1]+b'B',self.fs)); self.assertFalse(s.stage(self.app,self.fs[:-1]+b'Z'))
        self.assertFalse(s.copy_fs()); self.assertTrue(s.loader_intact())

    def test_corrupt_stage(self):
        s=self.sim(); self.assertTrue(s.stage(self.app,self.fs)); s.ram[s.plan.fs_stage]^=1
        self.assertFalse(s.copy_fs()); self.assertTrue(s.loader_intact())

    def test_fs_interruptions(self):
        for cut in (0,1,125,249):
            s=self.sim(); self.assertTrue(s.stage(self.app,self.fs)); tail=bytes(s.ram[FS_END:])
            self.assertFalse(s.copy_fs(cut)); self.assertTrue(s.loader_intact()); self.assertFalse(s.simulate_activation())
            self.assertTrue(s.copy_fs()); self.assertEqual(s.ram[FS_END:],tail)
            self.assertEqual(digest(s.ram[FS_START:FS_END]),digest(self.fs))

    def test_activation_interruptions_are_not_recoverable_by_design(self):
        for cut in (1,69,138):
            s=self.sim(); self.assertTrue(s.stage(self.app,self.fs)); self.assertTrue(s.copy_fs()); tail=bytes(s.ram[FS_END:])
            self.assertFalse(s.simulate_activation(cut)); self.assertFalse(s.loader_intact()); self.assertFalse(s.simulate_activation())
            self.assertEqual(s.ram[FS_END:],tail)

    def test_complete_copy_is_not_boot_proof(self):
        s=self.sim(); self.assertTrue(s.stage(self.app,self.fs)); self.assertTrue(s.copy_fs())
        self.assertTrue(s.simulate_activation()); self.assertEqual(s.phase,'COPIED_NOT_BOOT_VERIFIED')
        self.assertFalse(s.loader_intact()); self.assertEqual(digest(s.ram[:len(self.app)]),digest(self.app))

    def test_corrupt_fs_blocks_activation(self):
        s=self.sim(); self.assertTrue(s.stage(self.app,self.fs)); self.assertTrue(s.copy_fs()); s.ram[FS_START]^=1
        self.assertFalse(s.simulate_activation()); self.assertTrue(s.loader_intact())
