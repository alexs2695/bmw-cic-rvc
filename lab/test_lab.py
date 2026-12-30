"""Local regression checks. These tests never open a camera."""
import unittest
from unittest.mock import Mock

from mac_preview import macbook_name
from park import Steering
from picture import FRAME_SIZE, Video
from unittest.mock import patch


class LabTest(unittest.TestCase):
    def test_select_only_builtin(self):
        prefix = "AVFoundation video devices:\n[0] Lenovo\n[1] Schreibtischansicht-Kamera von „MacBook Pro“\n"
        suffix = "AVFoundation audio devices:\n[0] MacBook Pro Camera\n"
        with self.assertRaises(ValueError):
            macbook_name(prefix + suffix)
        name = "Kamera von „MacBook Pro“"
        self.assertEqual(macbook_name(prefix + "[2] " + name + "\n" + suffix), name)
        with self.assertRaises(ValueError):
            macbook_name(prefix + "[2] " + name + "\n[3] MacBook Pro Camera\n" + suffix)

    def test_guest_only_steering(self):
        client, video = Mock(), Video(None)
        steering = Steering(client, video)
        steering.set(-360)
        self.assertTrue(client.inj.call_args.args[0].endswith("91 91 FE 98 01 00 01"))
        steering.set(540)
        self.assertIs(video.payload, video.plate)
        self.assertEqual(len(video.payload), FRAME_SIZE)
        with self.assertRaises(ValueError):
            steering.set(541)
        self.assertEqual(client.inj.call_count, 2)

    @patch("park.time.monotonic")
    def test_refresh_and_invalidation(self, clock):
        client = Mock()
        steering = Steering(client, Mock())
        steering.number = 32767
        clock.return_value = 10
        steering.set(90)
        steering.refresh()
        self.assertEqual(steering.number, 1)
        clock.return_value = 10.6
        steering.refresh()
        self.assertTrue(client.inj.call_args.args[0].endswith("91 91 00 5A 01 00 02"))
        steering.set(0, False)
        clock.return_value = 20
        steering.refresh()
        self.assertEqual(client.inj.call_count, 3)
        self.assertTrue(client.inj.call_args.args[0].endswith("91 91 00 00 00 00 03"))


if __name__ == "__main__":
    unittest.main()
